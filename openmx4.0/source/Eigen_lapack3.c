/**********************************************************************
    Eigen_lapack3.c:

    Eigen_lapack3.c is a subroutine to solve a seqular equation without an
    overlap matrix using lapack's routines.

    Log of Eigen_lapack3.c:

       8/May/2014  Released by T.Ozaki

***********************************************************************/

#include <stdio.h>
#include <limits.h>
#include <stdint.h>
#include <math.h>
#include <stdlib.h>
#include "openmx_common.h"
#include "lapack_prototypes.h"

void Eigen_lapack3(double *a, double *ko, int n, int EVmax)
{
  int info = Eigen_lapack3_checked(a, ko, n, EVmax);
  if (info!=0){
    printf("Eigen_lapack: info=%d\n",info);
    exit(10);
  }
}

/* Report incomplete eigensystems to callers that can recover. */
int Eigen_lapack3_checked(double *a, double *ko, int n0, int EVmax)
{

  /*
    F77_NAME(dsyevx,DSYEVX)()
  
    input:  n;
    input:  a[n][n];  matrix A
    output: a[n][n];  eigevectors
    output: ko[n];    eigenvalues 
  */
    
  char  *JOBZ="V";
  char  *RANGE="I";
  char  *UPLO="L";

  INTEGER n=n0;
  INTEGER LDA=n0;
  double VL,VU; /* dummy */
  INTEGER IL,IU; 
  double ABSTOL=LAPACK_ABSTOL;

  INTEGER M;

  double *A,*Z;
  INTEGER LDZ=n;
  INTEGER LWORK;
  double *WORK;
  INTEGER *IWORK;
  INTEGER *IFAIL, INFO;

  int i,j;

  if (n<=0 || n>INT_MAX/8 || EVmax<=0 || EVmax>n ||
      (size_t)n>SIZE_MAX/sizeof(double)/n) return -1;

  A=(double*)malloc(sizeof(double)*n*n);
  Z=(double*)malloc(sizeof(double)*n*EVmax);

  LWORK=n*8;
  WORK=(double*)malloc(sizeof(double)*LWORK);
  IWORK=(INTEGER*)malloc(sizeof(INTEGER)*n*5);
  IFAIL=(INTEGER*)malloc(sizeof(INTEGER)*n);

  if (!A || !Z || !WORK || !IWORK || !IFAIL){
    INFO = -1;
    goto cleanup;
  }

  IL = 1;
  IU = EVmax;
 
  for (i=0; i<n; i++) {
    for (j=0; j<n; j++) {
      A[(size_t)i*n+j] = a[(size_t)i*n+j];
    }
  }

  F77_NAME(dsyevx,DSYEVX)( JOBZ, RANGE, UPLO, &n, A, &LDA, &VL, &VU, &IL, &IU,
			   &ABSTOL, &M, ko, Z, &LDZ, WORK, &LWORK, IWORK,
			   IFAIL, &INFO ); 

  if (INFO==0 && M!=EVmax) INFO = 1;
  if (INFO==0){
    /* store eigenvectors */
    for (i=0;i<EVmax;i++) {
      for (j=0;j<n;j++) {
	a[(size_t)i*n+j]= Z[(size_t)i*n+j];
      }
    }
  }

cleanup:
  free(IFAIL); free(IWORK); free(WORK); free(Z); free(A);

  return INFO;
}



