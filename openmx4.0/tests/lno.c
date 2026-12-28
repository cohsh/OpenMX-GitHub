/* Check the generalized residual and overlap orthogonality independently
   of eigenvector signs or rotations within degenerate subspaces. */
#include <stdio.h>
#include "../source/openmx_common.h"
#include "../source/lapack_prototypes.h"
#include "../source/lno_solver.h"

enum { N = 4 };

static LnoSolver solver;
static const char *required;

static int check_pair(int n, const double *h, const double *s, int expected)
{
  double a[N*N], b[N*N], x[N*N], factor[N*N], w[N];
  memcpy(a,h,sizeof(a));
  memcpy(b,s,sizeof(b));
  size_t before = solver.cpu_solves + solver.cuda_solves;
  int solved = lno_local_solve(&solver,n,a,b,w,x,factor,Threshold_OLP_Eigen);
  if (solved != expected || memcmp(a,h,sizeof(a)) || memcmp(b,s,sizeof(b))) return 1;
  if (solver.cpu_solves + solver.cuda_solves != before + solved) return 1;
  if (!solved) return 0;
  if (required && (!strcmp(required,"cuda") ? solver.cpu_solves : solver.cuda_solves)) return 1;
  for (int i=0; i<n; ++i){
    for (int j=0; j<=i; ++j){
      double entry = 0.0;
      for (int k=0; k<=j; ++k) entry += factor[k*n+i]*factor[k*n+j];
      if (!(fabs(entry-s[i*n+j])<1e-12*fabs(s[i*n+i]))) return 1;
    }
  }
  for (int k=0; k<n; ++k){
    if (k && w[k]<w[k-1]) return 1;
    double sx[N] = {0};
    for (int i=0; i<n; ++i){
      double hx = 0.0;
      for (int j=0; j<n; ++j){
        hx += h[i*n+j]*x[k*n+j];
        sx[i] += s[i*n+j]*x[k*n+j];
      }
      if (!(fabs(hx-w[k]*sx[i])<1e-12)) return 1;
    }
    for (int j=0; j<n; ++j){
      double dot = 0.0;
      for (int i=0; i<n; ++i) dot += sx[i]*x[j*n+i];
      if (!(fabs(dot-(j==k))<1e-12)) return 1;
    }
  }
  return 0;
}

int main(int argc, char **argv)
{
  double h[] = {1,2,0,0, 2,3,0,1, 0,0,-1,2, 0,1,2,4};
  double s[] = {2,.5,0,0, .5,1,0,0, 0,0,3,0, 0,0,0,1};
  double small_h[N*N] = {1,2,2,3}, small_s[N*N] = {2,.5,.5,1};
  if (argc > 1) {
    required = argv[1];
    if (argc != 2 || (strcmp(required,"cpu") && strcmp(required,"cuda"))) return 1;
  }
  if (check_pair(1,small_h,small_s,1) || check_pair(2,small_h,small_s,1) ||
      check_pair(N,h,s,1) || check_pair(N,s,s,1)) return 1;
  /* Grow the workspace, change the overlap at fixed order and shrink. */
  s[0] = 4.0;
  if (check_pair(N,h,s,1) || check_pair(2,small_h,small_s,1)) return 1;
  s[1] = 0.0;
  if (check_pair(N,h,s,0)) return 1;
  s[1] = .5;
  const double bad[] = {0.0, -1.0, 1e-14, 1e-8, NAN};
  for (size_t i=0; i<sizeof(bad)/sizeof(bad[0]); ++i){
    s[N*N-1] = bad[i];
    if (check_pair(N,h,s,0)) return 1;
  }
  /* A uniformly small, well-conditioned overlap must still pass the
     absolute cutoff. Scale H as well to keep the eigenvalues bounded. */
  double scaled[N*N] = {0};
  for (int i=0; i<N; ++i) scaled[i*N+i] = 0.5*Threshold_OLP_Eigen;
  if (check_pair(N,scaled,scaled,0)) return 1;
  for (int i=0; i<N; ++i) scaled[i*N+i] *= 4.0;
  if (check_pair(N,scaled,scaled,1)) return 1;
  lno_solver_release(&solver);
  if (check_pair(2,small_h,small_s,1)) return 1;
  lno_solver_release(&solver);
  puts("DC-LNO generalized eigenproblem checks passed.");
  return 0;
}
