/**********************************************************************
    Eigen_lapack.c:

    Real symmetric eigensystems for the OpenMX matrix layouts.

    Log of Eigen_lapack.c:

       Dec/10/2002  Released by H.Kino
       Nov/22/2004  Modified by T.Ozaki
       Apr/18/2013  Strided interface modified by A.M.Ito
       May/08/2014  Packed interface released by T.Ozaki

***********************************************************************/

#include <stdio.h>
#include <stdint.h>
#include <limits.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "openmx_common.h"
#include "lapack_prototypes.h"

enum RealDriver { Selected, Divide, Robust };

/* Row pointers and padded Krylov matrices are one-based. The packed
   interface uses zero-based indices. Both flat layouts return contiguous
   eigenvectors in LAPACK column order. */
typedef struct {
  double **rows, *flat;
  int pitch;
} RealMatrix;

/* Check the packed LAPACK columns before replacing the caller's matrix.
   The input is still available if a driver fails or returns too few pairs. */
static int eigenpairs_ok(const double *values, const double *vectors, int n, int count)
{
  for (int i=0; i<count; i++){
    if (!isfinite(values[i]) || (i && values[i]<values[i-1])) return 0;
    double norm = 0.0;
    for (int k=0; k<n; k++){
      double v = vectors[(size_t)i*n+k];
      norm += v*v;
    }
    if (!isfinite(norm) || fabs(norm-1.0)>1.0e-5) return 0;
  }
  int step = count<=20 ? 1 : 20;
  for (int i=0; i<count; i+=step){
    for (int j=i+step; j<count; j+=step){
      double dot = 0;
      for (int k=0; k<n; k++)
        dot += vectors[(size_t)i*n+k]*vectors[(size_t)j*n+k];
      if (!isfinite(dot) || fabs(dot)>1.0e-5) return 0;
    }
  }
  return 1;
}

static int symmetric_lapack(RealMatrix a, double *ko, int n, int count, enum RealDriver driver)
{
  int divide = driver==Divide;
  if (driver==Robust && n>INT_MAX/26) return 0;
  if (divide && 1.0+6.0*n+2.0*n*n>INT_MAX) return 0;
  INTEGER lwork = divide ? 1+6*n+2*n*n : (driver==Robust ? 26 : 8)*n;
  INTEGER liwork = divide ? 3+5*n : (driver==Robust ? 10 : 5)*n;
  if ((size_t)lwork>SIZE_MAX/sizeof(double) || (size_t)liwork>SIZE_MAX/sizeof(INTEGER))
    return 0;
  double *values = malloc(sizeof(double)*n);
  double *matrix = malloc(sizeof(double)*n*n);
  double *vectors = divide ? matrix : malloc(sizeof(double)*n*count);
  double *work = malloc(sizeof(double)*lwork);
  INTEGER *iwork = malloc(sizeof(INTEGER)*liwork);
  /* DSYEVX returns failed indices, DSYEVR returns support intervals. */
  INTEGER *aux = divide ? NULL : malloc(sizeof(INTEGER)*n*(driver==Robust ? 2 : 1));
  int ok = 0;
  if (values && matrix && vectors && work && iwork && (divide || aux)){
    /* Preserve the original upper triangle in the row-major input. */
    size_t base = a.pitch!=n;
    for (int i=0; i<n; i++){
      const double *row = a.rows ? a.rows[i+1]+1 : a.flat+(i+base)*a.pitch+base;
      memcpy(matrix+(size_t)i*n+i,row+i,sizeof(double)*(n-i));
    }

    INTEGER info, found = n;
    if (divide)
      F77_NAME(dsyevd,DSYEVD)("V","L",&n,matrix,&n,values,work,&lwork,iwork,&liwork,&info);
    else {
      double low = 0, high = 0, tolerance = LAPACK_ABSTOL;
      INTEGER first = 1;
      /* Both range drivers request the same eigenpairs and tolerance. */
#define RANGE_ARGS "V","I","L",&n,matrix,&n,&low,&high,&first,&count,&tolerance,&found,values,vectors,&n
      if (driver==Selected)
        F77_NAME(dsyevx,DSYEVX)(RANGE_ARGS,work,&lwork,iwork,aux,&info);
      else
        F77_NAME(dsyevr,DSYEVR)(RANGE_ARGS,aux,work,&lwork,iwork,&liwork,&info);
#undef RANGE_ARGS
    }
    ok = info==0 && found==(divide ? n : count) && eigenpairs_ok(values,vectors,n,count);
    if (ok){
      if (a.rows){
        for (int i=0; i<count; i++)
          for (int j=0; j<n; j++) a.rows[j+1][i+1] = vectors[(size_t)i*n+j];
      }
      else memcpy(a.flat,vectors,sizeof(double)*n*count);
      memcpy(ko+base,values,sizeof(double)*count);
    }
  }
  free(aux);
  free(iwork);
  free(work);
  if (!divide) free(vectors);
  free(matrix);
  free(values);
  return ok;
}

static int solve_real(RealMatrix a, double *ko, int n, int count, enum RealDriver first)
{
  if (n<=0 || count<=0 || count>n || n>INT_MAX/8 ||
      (size_t)n>SIZE_MAX/sizeof(double)/n || !ko ||
      (!a.rows && (!a.flat || a.pitch<n ||
                   (size_t)a.pitch>SIZE_MAX/sizeof(double)/(n+1)))) return -1;

  /* Select the fallback independently for each solve. No driver
     modifies either caller buffer unless its output passes the checks. */
  enum RealDriver second = first==Divide ? Selected : Divide;
  if (symmetric_lapack(a,ko,n,count,first) ||
      symmetric_lapack(a,ko,n,count,second) ||
      symmetric_lapack(a,ko,n,count,Robust)) return 0;
  return 1;
}

static void require_real(RealMatrix a, double *ko, int n, int count, enum RealDriver first)
{
  if (count==0 && n>=0) return;
  if (solve_real(a,ko,n,count,first)!=0){
    fprintf(stderr,"Real eigensolver failed to return a valid basis.\n");
    abort();
  }
}

void Eigen_lapack(double **a, double *ko, int n, int EVmax)
{
  require_real((RealMatrix){.rows=a},ko,n,EVmax,Selected);
}

void Eigen_lapack_d(double **a, double *ko, int n, int EVmax)
{
  require_real((RealMatrix){.rows=a},ko,n,EVmax,Divide);
}

#ifndef kcomp
void Eigen_lapack2(double *a, int csize, double *ko, int n, int EVmax)
{
  require_real((RealMatrix){NULL,a,csize>n ? csize : 0},ko,n,EVmax,Selected);
}
#endif

void Eigen_lapack3(double *a, double *ko, int n, int EVmax)
{
  require_real((RealMatrix){NULL,a,n},ko,n,EVmax,Selected);
}

int Eigen_lapack3_checked(double *a, double *ko, int n, int EVmax)
{
  return solve_real((RealMatrix){NULL,a,n},ko,n,EVmax,Selected);
}
