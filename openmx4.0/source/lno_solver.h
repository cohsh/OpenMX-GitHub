#ifndef OPENMX_LNO_SOLVER_H
#define OPENMX_LNO_SOLVER_H

#include <float.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void F77_NAME(dsygvd,DSYGVD)(INTEGER *, char *, char *, INTEGER *, double *, INTEGER *,
                              double *, INTEGER *, double *, double *, INTEGER *,
                              INTEGER *, INTEGER *, INTEGER *);
void F77_NAME(dpocon,DPOCON)(char *, INTEGER *, double *, INTEGER *, double *, double *,
                              double *, INTEGER *, INTEGER *);

#ifdef OPENMX_USE_CUDA
#include "lno_cuda.h"
#endif

/* Avoid starting a thread team for small matrix passes. */
enum { LnoParallelElements = 256*256 };

typedef struct {
  int initialized, requested, enabled;
  size_t cuda_solves, cpu_solves, rejected;
#ifdef OPENMX_USE_CUDA
  LnoCuda gpu;
#endif
} LnoSolver;

static void lno_solver_release(LnoSolver *solver)
{
#ifdef OPENMX_USE_CUDA
  lno_cuda_release(&solver->gpu);
#endif
  *solver = (LnoSolver){0};
}

static void lno_solver_init(LnoSolver *solver)
{
  const char *name = getenv("OPENMX_LNO_BACKEND");
  solver->initialized = 1;
  if (!name || !*name || !strcmp(name,"cpu")) return;
  if (strcmp(name,"cuda")) {
    fprintf(stderr,"DC-LNO: unknown backend, using LAPACK.\n");
    return;
  }
  solver->requested = 1;
#ifdef OPENMX_USE_CUDA
  solver->enabled = 1;
#else
  fprintf(stderr,"DC-LNO: CUDA support was not built, using LAPACK.\n");
#endif
}

/* Solve H x = S x e on one rank. Preserve both inputs for the spectral
   reduction if the overlap is singular or poorly conditioned. */
static int lno_local_solve(LnoSolver *solver, INTEGER n, const double *h, const double *s,
                           double *values, double *vectors, double *factor, double threshold)
{
  INTEGER type = 1, info, lwork = -1, liwork = -1, count;
  double length, norm = 0.0, rcond;
  if (n < 1 || n > (INT_MAX-3)/5 || (size_t)n > SIZE_MAX/sizeof(double)/n ||
      1.0 + 6.0*n + 2.0*n*n > INT_MAX) return 0;
  const size_t elements = (size_t)n*n;
  const double tolerance = sqrt(DBL_EPSILON);
  int invalid = 0;
  /* Keep each column sum in its original order. Distribute strips of
     adjacent columns to balance the triangular symmetry checks. */
#pragma omp parallel for if(elements >= LnoParallelElements) schedule(static,16) reduction(max:norm) reduction(|:invalid)
  for (INTEGER j = 0; j < n; ++j) {
    double sum = 0.0;
    for (INTEGER i = 0; i < n; ++i) {
      size_t ij = (size_t)j*n+i, ji = (size_t)i*n+j;
      if (!isfinite(h[ij]) ||
          (i > j && (fabs(h[ij]-h[ji]) > tolerance*(1.0+fabs(h[ij])) ||
                     fabs(s[ij]-s[ji]) > tolerance*(1.0+fabs(s[ij]))))) {
        invalid = 1;
        break;
      }
      sum += fabs(s[ij]);
    }
    if (!isfinite(sum)) invalid = 1;
    if (sum > norm) norm = sum;
  }
  if (invalid || norm == 0.0) return 0;

  if (!solver->initialized) lno_solver_init(solver);
  int device = 0;
#ifdef OPENMX_USE_CUDA
  if (solver->enabled) {
    device = lno_cuda_solve(&solver->gpu,n,h,s,values,vectors,factor,&info);
    if (!device) {
      fprintf(stderr,"DC-LNO: CUDA unavailable or failed, switching to LAPACK.\n");
      lno_cuda_release(&solver->gpu);
      solver->enabled = 0;
    }
  }
#endif
  if (device) {
    /* Only DPOCON needs host scratch after a successful device solve. */
    if (info) return 0;
    lwork = 3*n;
    liwork = n;
  }
  else {
    F77_NAME(dsygvd,DSYGVD)(&type,"V","L",&n,vectors,&n,factor,&n,values,
                             &length,&lwork,&count,&liwork,&info);
    if (info || !(length >= 1.0 && length <= INT_MAX) || count < n ||
        length > SIZE_MAX/sizeof(double) || (size_t)count > SIZE_MAX/sizeof(INTEGER)) return 0;
    lwork = length < 3*n ? 3*n : (INTEGER)length;
    liwork = count;
  }
  double *work = malloc(sizeof(double)*lwork);
  INTEGER *iwork = malloc(sizeof(INTEGER)*liwork);
  int ok = 0;
  if (work && iwork) {
    if (!device) {
      memcpy(vectors,h,sizeof(double)*n*n);
      memcpy(factor,s,sizeof(double)*n*n);
      F77_NAME(dsygvd,DSYGVD)(&type,"V","L",&n,vectors,&n,factor,&n,values,
                               work,&lwork,iwork,&liwork,&info);
    }
    if (!info) {
      F77_NAME(dpocon,DPOCON)("L",&n,factor,&n,&norm,&rcond,work,iwork,&info);
      /* Guard both relative conditioning and the estimated inverse norm. */
      ok = !info && isfinite(rcond) && rcond > tolerance && norm*rcond > threshold;
      for (INTEGER i = 0; i < n && ok; ++i) ok = isfinite(values[i]) &&
        (!i || values[i-1] <= values[i]);
      if (ok) {
#pragma omp parallel for simd if(elements >= LnoParallelElements) reduction(|:invalid)
        for (size_t i = 0; i < elements; ++i) invalid |= !isfinite(vectors[i]);
        ok = !invalid;
      }
    }
  }
  free(iwork);
  free(work);
  if (ok) {
    if (device) ++solver->cuda_solves;
    else ++solver->cpu_solves;
  }
  return ok;
}

#endif
