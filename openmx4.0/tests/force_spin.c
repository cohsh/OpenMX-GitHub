/* Independent angular momentum identities in the real orbital basis. */
#include <float.h>
#include <math.h>
#include <stdio.h>
#include "../source/openmx_common.h"
#include "../source/force_spin.h"

static int shell(int l, int axis)
{
  int n = 2*l+1;
  double generator[3][7][7] = {0};
  for (int i=0; i<n; i++){
    for (int j=0; j<n; j++){
      double a[7] = {0}, b[7] = {0};
      a[i] = b[j] = 1.0;
      dcomplex sum[3][3] = {0};
      spin_angular(sum, axis, l, n, 1, a, b, 1);
      generator[0][i][j] = sum[2][axis].r;
      generator[1][i][j] = sum[2][axis].i;
      generator[2][i][j] = sum[1][axis].i;
      if (sum[0][axis].i!=-sum[1][axis].i) return 1;
      spin_angular(sum, axis, l, n, -1, a, b, 1);
      for (int s=0; s<3; s++)
        for (int d=0; d<3; d++)
          if (sum[s][d].r!=0.0 || sum[s][d].i!=0.0) return 1;
      spin_angular(sum, axis, l, n, 1, a, b, 0);
      if (sum[2][axis].r!=0 || sum[2][axis].i!=0 || sum[1][axis].i!=generator[2][i][j])
        return 1;
    }
  }

  /* Real antisymmetric generators satisfy [A,B] = C in cyclic order,
     and their squared norms sum to l(l+1) times the identity. */
  const double tolerance = 64*DBL_EPSILON;
  for (int i=0; i<n; i++){
    for (int j=0; j<n; j++){
      double norm = 0.0;
      for (int d=0; d<3; d++){
        int u = (d+1)%3, v = (d+2)%3;
        if (generator[d][i][j]!=-generator[d][j][i]) return 1;
        double commutator = 0.0;
        for (int k=0; k<n; k++){
          commutator += generator[u][i][k]*generator[v][k][j]
                      - generator[v][i][k]*generator[u][k][j];
          norm += generator[d][i][k]*generator[d][j][k];
        }
        if (!(fabs(commutator-generator[d][i][j])<=tolerance)) return 1;
      }
      if (!(fabs(norm-(i==j ? l*(l+1) : 0))<=tolerance)) return 1;
    }
  }
  return 0;
}

int main(void)
{
  for (int l=0; l<=3; l++){
    for (int d=0; d<3; d++){
      if (shell(l, d)){
        fprintf(stderr, "Angular check failed at l=%d, axis=%d\n", l, d);
        return 1;
      }
    }
  }
  puts("Angular momentum checks passed");
  return 0;
}
