/* Compare retained DC states with an independent spin splitting.
   The Hermitian test Hamiltonian is H (x) I - delta S (x) sigma_y. */
#include <stdio.h>
#include <math.h>
#include "../source/openmx_common.h"
#include "../source/lapack_prototypes.h"
#include "../source/dc_solver.h"

/* The retained spinor width spans full and partial SIMD blocks. */
enum { N = 10, M = 2*N };

static int small(double value)
{
  return isfinite(value) && fabs(value)<1.0e-9;
}

static int check(int drop, double edge)
{
  double overlap[N+1][N+1] = {0};
  double a[N+1][N+1] = {0}, b[N+1][N+1] = {0}, values[M+1];
  dcomplex h[M+1][M+1] = {0}, z[M+1][M+1] = {0};
  double *x[N+1], *real[N+1], *v[N+1];
  dcomplex *matrix[M+1], *c[M+1];
  double s[N+1] = {0, 2.0, 0.5, 4.0};
  double original[N+1][N+1];
  const double delta = 0.125;
  for (int i=0; i<=M; i++){
    matrix[i]=h[i]; c[i]=z[i];
    if (i<=N){
      x[i]=overlap[i]; real[i]=a[i]; v[i]=b[i];
      if (i>3) s[i]=i+1;
      if (i<=drop) s[i]=0.5*Threshold_OLP_Eigen;
    }
  }
  if (edge) s[drop+1]=edge;
  for (int i=1; i<=N; i++){
    x[i][i]=s[i];
    for (int j=1; j<=N; j++){
      double value = (i==j ? 2*i : 0.25)*sqrt(s[i]*s[j]);
      original[i][j]=a[i][j]=value;
      h[i][j].r=h[i+N][j+N].r=value;
    }
    h[i][i+N].i=delta*s[i];
    h[i+N][i].i=-delta*s[i];
  }
  DcSpace space = {N,N,dc_overlap_basis(x,values,N,1),x,values,NULL};
  if (space.first!=drop+1) return 1;
  dc_real_solve(space,real,v);
  double eigen[N+1];
  for (int k=1; k<=N-drop; k++){
    eigen[k]=values[k];
    double norm=0;
    for (int i=1; i<=N; i++){
      norm += s[i]*v[i][k]*v[i][k];
      if (i<=drop){
        if (!small(v[i][k])) return 2;
        continue;
      }
      double residual = -values[k]*s[i]*v[i][k];
      for (int j=1; j<=N; j++) residual += original[i][j]*v[j][k];
      if (!small(residual/sqrt(s[i]))) return 3;
    }
    if (!small(norm-1)) return 4;
  }
  for (int k=1; k<=M; k++) values[k]=NAN;
  if (space.first!=dc_overlap_basis(x,values,N,0) || !isnan(values[1])) return 5;
  dc_spinor_solve(space,matrix,c);
  for (int k=1; k<=2*(N-drop); k++){
    int sign = k%2 ? 1 : -1;
    if (!small(values[k]-eigen[(k+1)/2]+sign*delta)) return 6;
    double norm=0, sy=0, real=0, imag=0;
    for (int i=1; i<=N; i++){
      dcomplex u=c[i][k], d=c[N+i][k];
      norm += s[i]*(u.r*u.r+u.i*u.i+d.r*d.r+d.i*d.i);
      sy += 2*s[i]*(u.r*d.i-u.i*d.r);
      real += s[i]*v[i][(k+1)/2]*u.r;
      imag += s[i]*v[i][(k+1)/2]*u.i;
    }
    if (!small(norm-1) || !small(sy-sign) || !small(2*(real*real+imag*imag)-1)) return 7;
  }
  return 0;
}

int main(void)
{
  for (int dropped=0; dropped<N; dropped++){
    for (int boundary=0; boundary<=1; boundary++){
      int error=check(dropped,boundary ? Threshold_OLP_Eigen : 0.0);
      if (error){
        fprintf(stderr,"DC check %d failed for %d discarded modes, boundary=%d\n",
                error,dropped,boundary);
        return 1;
      }
    }
  }
  puts("DC overlap, cache and spinor checks passed");
  return 0;
}
