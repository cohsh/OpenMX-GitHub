#ifndef OPENMX_LNO_SOLVER_H
#define OPENMX_LNO_SOLVER_H

#include <float.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void F77_NAME(dsygvd,DSYGVD)(INTEGER *, char *, char *, INTEGER *, double *, INTEGER *,
                              double *, INTEGER *, double *, double *, INTEGER *,
                              INTEGER *, INTEGER *, INTEGER *);
void F77_NAME(dpocon,DPOCON)(char *, INTEGER *, double *, INTEGER *, double *, double *,
                              double *, INTEGER *, INTEGER *);

/* Solve H x = S x e on one rank. Preserve both inputs for the spectral
   reduction if the overlap is singular or poorly conditioned. */
static int lno_local_solve(INTEGER n, const double *h, const double *s, double *values,
                           double *vectors, double *factor, double threshold)
{
  INTEGER type = 1, info, lwork = -1, liwork = -1, count;
  double length, norm = 0.0, rcond;
  if (n < 1 || n > (INT_MAX-3)/5 || (size_t)n > SIZE_MAX/sizeof(double)/n ||
      1.0 + 6.0*n + 2.0*n*n > INT_MAX) return 0;
  for (INTEGER j = 0; j < n; ++j) {
    double sum = 0.0;
    for (INTEGER i = 0; i < n; ++i) {
      size_t ij = (size_t)j*n+i, ji = (size_t)i*n+j;
      if (!isfinite(h[ij])) return 0;
      if (i > j && (fabs(h[ij]-h[ji]) > sqrt(DBL_EPSILON)*(1.0+fabs(h[ij])) ||
                    fabs(s[ij]-s[ji]) > sqrt(DBL_EPSILON)*(1.0+fabs(s[ij])))) return 0;
      sum += fabs(s[ij]);
    }
    if (!isfinite(sum)) return 0;
    if (sum > norm) norm = sum;
  }
  if (norm == 0.0) return 0;

  F77_NAME(dsygvd,DSYGVD)(&type,"V","L",&n,vectors,&n,factor,&n,values,
                           &length,&lwork,&count,&liwork,&info);
  if (info || !(length >= 3.0*n && length <= INT_MAX) || count < n ||
      length > SIZE_MAX/sizeof(double) || (size_t)count > SIZE_MAX/sizeof(INTEGER)) return 0;
  lwork = (INTEGER)length;
  liwork = count;
  double *work = malloc(sizeof(double)*lwork);
  INTEGER *iwork = malloc(sizeof(INTEGER)*liwork);
  int ok = 0;
  if (work && iwork) {
    memcpy(vectors,h,sizeof(double)*n*n);
    memcpy(factor,s,sizeof(double)*n*n);
    F77_NAME(dsygvd,DSYGVD)(&type,"V","L",&n,vectors,&n,factor,&n,values,
                             work,&lwork,iwork,&liwork,&info);
    if (!info) {
      F77_NAME(dpocon,DPOCON)("L",&n,factor,&n,&norm,&rcond,work,iwork,&info);
      /* Guard both relative conditioning and the estimated inverse norm. */
      ok = !info && isfinite(rcond) && rcond > sqrt(DBL_EPSILON) && norm*rcond > threshold;
      for (INTEGER i = 0; i < n && ok; ++i) ok = isfinite(values[i]);
      for (size_t i = 0; i < (size_t)n*n && ok; ++i) ok = isfinite(vectors[i]);
    }
  }
  free(iwork);
  free(work);
  return ok;
}

#endif
