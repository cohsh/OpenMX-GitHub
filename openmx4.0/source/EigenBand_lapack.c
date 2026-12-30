/* Hermitian eigenproblems in the one-based OpenMX spinor basis. */
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "openmx_common.h"
#include "lapack_prototypes.h"

/* Only the lower triangle is referenced. Repack it before each attempt
   because both LAPACK drivers destroy their input. */
static int hermitian_solve(dcomplex **a, double *w, int n, int count, int vectors,
                           int selected)
{
  INTEGER info, found = n, lwork = 3*n;
  dcomplex *matrix = malloc(sizeof(*matrix)*n*n);
  dcomplex *z = selected ? malloc(sizeof(*z)*n*count) : matrix;
  dcomplex *work = malloc(sizeof(*work)*lwork);
  double *rwork = malloc(sizeof(*rwork)*7*n);
  double *values = malloc(sizeof(*values)*n);
  INTEGER *indices = selected ? malloc(sizeof(*indices)*6*n) : NULL;
  int ok = 0;
  if (matrix && z && work && rwork && values && (!selected || indices)){
    for (int j=0; j<n; j++)
      for (int i=j; i<n; i++) matrix[(size_t)j*n+i] = a[i+1][j+1];

    if (selected){
      double low = 0, high = 0, tolerance = LAPACK_ABSTOL;
      INTEGER first = 1;
      F77_NAME(zheevx,ZHEEVX)("V","I","L",&n,matrix,&n,&low,&high,&first,&count,
                              &tolerance,&found,values,z,&n,work,&lwork,rwork,
                              indices,indices+5*n,&info);
    }
    else F77_NAME(zheev,ZHEEV)("V","L",&n,matrix,&n,values,work,&lwork,rwork,&info);
    ok = info==0 && found==(selected ? count : n);
    for (int j=0; ok && j<count; j++){
      double norm = 0.0;
      for (int i=0; i<n; i++){
        dcomplex v = z[(size_t)j*n+i];
        norm += v.r*v.r+v.i*v.i;
      }
      ok = isfinite(values[j]) && (!j || values[j]>=values[j-1]) &&
           isfinite(norm) && fabs(norm-1.0)<=1.0e-5;
    }
    if (ok){
      for (int j=0; j<count; j++){
        w[j+1] = values[j];
        if (vectors)
          for (int i=0; i<n; i++) a[i+1][j+1] = z[(size_t)j*n+i];
      }
    }
  }
  free(indices);
  free(values);
  free(rwork);
  free(work);
  if (selected) free(z);
  free(matrix);
  return ok;
}

void EigenBand_lapack(dcomplex **a, double *w, int n, int count, int ev_flag)
{
  if (count==0 && n>=0) return;
  if (n>0 && count>0 && count<=n && n<=INT_MAX/7 &&
      (size_t)n<=SIZE_MAX/sizeof(dcomplex)/n &&
      (hermitian_solve(a,w,n,count,ev_flag==1,1) ||
       hermitian_solve(a,w,n,count,ev_flag==1,0))) return;
  fprintf(stderr,"Hermitian eigensolver failed to return a valid basis.\n");
  abort();
}
