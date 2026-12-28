/* Check the generalized residual and overlap orthogonality independently
   of eigenvector signs or rotations within degenerate subspaces. */
#include <stdio.h>
#include "../source/openmx_common.h"
#include "../source/lapack_prototypes.h"
#include "../source/lno_solver.h"

enum { N = 4 };

static int check_pair(const double *h, const double *s, int expected)
{
  double a[N*N], b[N*N], x[N*N], factor[N*N], w[N];
  memcpy(a,h,sizeof(a));
  memcpy(b,s,sizeof(b));
  int solved = lno_local_solve(N,a,b,w,x,factor,Threshold_OLP_Eigen);
  if (solved != expected || memcmp(a,h,sizeof(a)) || memcmp(b,s,sizeof(b))) return 1;
  if (!solved) return 0;
  for (int k=0; k<N; ++k){
    if (k && w[k]<w[k-1]) return 1;
    double sx[N] = {0};
    for (int i=0; i<N; ++i){
      double hx = 0.0;
      for (int j=0; j<N; ++j){
        hx += h[i*N+j]*x[k*N+j];
        sx[i] += s[i*N+j]*x[k*N+j];
      }
      if (!(fabs(hx-w[k]*sx[i])<1e-12)) return 1;
    }
    for (int j=0; j<N; ++j){
      double dot = 0.0;
      for (int i=0; i<N; ++i) dot += sx[i]*x[j*N+i];
      if (!(fabs(dot-(j==k))<1e-12)) return 1;
    }
  }
  return 0;
}

int main(void)
{
  double h[] = {1,2,0,0, 2,3,0,1, 0,0,-1,2, 0,1,2,4};
  double s[] = {2,.5,0,0, .5,1,0,0, 0,0,3,0, 0,0,0,1};
  if (check_pair(h,s,1) || check_pair(s,s,1)) return 1;
  s[1] = 0.0;
  if (check_pair(h,s,0)) return 1;
  s[1] = .5;
  const double bad[] = {0.0, -1.0, 1e-14, NAN};
  for (size_t i=0; i<sizeof(bad)/sizeof(bad[0]); ++i){
    s[N*N-1] = bad[i];
    if (check_pair(h,s,0)) return 1;
  }
  puts("DC-LNO generalized eigenproblem checks passed.");
  return 0;
}
