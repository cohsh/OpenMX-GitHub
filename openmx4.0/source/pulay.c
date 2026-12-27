/* Coefficients for the OpenMX density matrix, reciprocal-space and
   Hamiltonian mixers. The residual metrics belong to the individual
   mixers. All use the same constrained minimum of c^T G c. */

#include <float.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "openmx_common.h"
#include "lapack_prototypes.h"
#include "pulay.h"

/* Mixing_H applies the shift to every eigenvalue, including the
   constraint mode. Apply the shifted inverse to one right-hand side. */
static const double h_shift = 1.0e-13;

static int solve_shifted(int n, double *matrix, double *x)
{
  int i, k;
  double *weights = malloc(sizeof(*weights)*n);
  int ok = weights && Eigen_lapack3_checked(matrix, weights, n, n)==0;

  for (k=0; ok && k<n; k++){
    const double *q = matrix + (size_t)k*n;
    double d = weights[k] + h_shift;
    double projection = 0.0;
    if (!isfinite(d) || d==0.0){
      ok = 0;
      break;
    }
    for (i=0; i<n; i++) projection += q[i]*x[i];
    weights[k] = projection*(1.0/d);
    ok = isfinite(weights[k]);
  }
  for (i=0; ok && i<n; i++){
    double sum = 0.0;
    for (k=0; k<n; k++) sum += matrix[(size_t)k*n+i]*weights[k];
    x[i] = sum;
    ok = isfinite(sum);
  }
  free(weights);
  return ok;
}

/* Check the original equations, including the shifted constraint for H.
   The allowance scales with the length and magnitude of the dot products. */
static int valid_solution(int m, double **gram, double scale,
                          const double *x, double shift)
{
  int i, j;
  double tolerance = 64.0*(m+1)*DBL_EPSILON;
  double residual = 1.0 + shift*x[m];
  double bound = 1.0 + fabs(shift*x[m]);

  if (!isfinite(x[m])) return 0;
  for (i=0; i<m; i++){
    if (!isfinite(x[i])) return 0;
    residual -= x[i];
    bound += fabs(x[i]);
  }
  if (!isfinite(bound) || fabs(residual)>tolerance*bound) return 0;

  for (i=0; i<m; i++){
    residual = shift*x[i] - x[m];
    bound = fabs(shift*x[i]) + fabs(x[m]);
    for (j=0; j<m; j++){
      double term = (gram[i][j]/scale)*x[j];
      residual += term;
      bound += fabs(term);
    }
    if (!isfinite(bound) || fabs(residual)>tolerance*bound) return 0;
  }
  return 1;
}

/* Solve [ G -1 ; -1^T 0 ] [ c ; lambda ] = [ 0 ; -1 ].
   ADIIS uses the opposite sign for lambda. GR-Pulay's normalized
   inverse column sums give the same c for nonsingular G. */
int Pulay_Coefficients(int m, double **gram, double *coeff,
                       enum Pulay_Method method)
{
  int i, j, n, ok = 0;
  double scale = 1.0;
  double *matrix = NULL, *x = NULL;

  if (m<=0) return 0;
  if (m>=INT_MAX/8) goto finish;
  n = m+1;
  if ((size_t)n>SIZE_MAX/sizeof(double)/n) goto finish;
  for (i=0; i<m; i++){
    for (j=0; j<m; j++){
      if (!isfinite(gram[i][j])) goto finish;
    }
  }
  if (method==PULAY_GR) scale = gram[0][0];
  if ((m==1 && method!=PULAY_HAMILTONIAN) || scale==0.0){
    /* One history has unit weight. A zero GR residual already minimizes
       the norm at the predicted density, which is history zero. */
    for (i=0; i<m; i++) coeff[i] = (i==0);
    return 1;
  }

  matrix = malloc(sizeof(*matrix)*n*n);
  x = calloc(n, sizeof(*x));
  if (!matrix || !x) goto finish;
  for (j=0; j<m; j++){
    double *column = matrix + (size_t)j*n;
    for (i=0; i<m; i++){
      column[i] = gram[i][j]/scale;
      if (!isfinite(column[i])) goto finish;
    }
    column[m] = -1.0;
    matrix[(size_t)m*n+j] = -1.0;
  }
  matrix[(size_t)m*n+m] = 0.0;
  x[m] = -1.0;

  /* Shifting every eigenvalue is equivalent to adding the shift to
     every diagonal entry of the augmented system, including the last.
     Solve it directly to avoid reconstructing the inverse from eigenpairs. */
  const double shift = method==PULAY_HAMILTONIAN ? h_shift : 0.0;
  for (i=0; i<n; i++) matrix[(size_t)i*n+i] += shift;
  INTEGER nrhs = 1, info, *pivot = malloc(sizeof(*pivot)*n);
  if (!pivot) goto finish;
  F77_NAME(dgesv,DGESV)(&n, &nrhs, matrix, &n, pivot, x, &n, &info);
  free(pivot);
  ok = info==0 && valid_solution(m, gram, scale, x, shift);

finish:
  if (ok){
    for (i=0; i<m; i++) coeff[i] = x[i];
  }
  else{
    /* Preserve the two-history fallback in the original mixers.
       GR-Pulay has the predicted density at the head of the history. */
    for (i=0; i<m; i++) coeff[i] = (i==0);
    if (m>1 && method!=PULAY_GR){
      coeff[0] = method==PULAY_HAMILTONIAN ? 0.05 : 0.1;
      coeff[1] = 1.0-coeff[0];
    }
  }
  free(x);
  free(matrix);
  return ok;
}

void Pulay_Hamiltonian_Response(int m, double **matrix, double *rhs)
{
  int i, j, ok = 0;
  double *a = NULL;
  if (m<=0) return;
  if (m<INT_MAX/8 && (size_t)m<=SIZE_MAX/sizeof(*a)/m){
    a = malloc(sizeof(*a)*m*m);
  }
  if (a){
    for (j=0; j<m; j++){
      for (i=0; i<m; i++) a[(size_t)j*m+i] = matrix[i][j];
    }
    ok = solve_shifted(m, a, rhs);
  }
  if (!ok) for (i=0; i<m; i++) rhs[i] = 0.0;
  free(a);
}
