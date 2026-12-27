/* Check a skew cell with shear using finite differences and a factored norm. */
#include <math.h>
#include <stdio.h>
#include "../source/md_cell.h"

int main(void)
{
  double basis[4][4] = {{0}, {0,2,-1,1}, {0,1,3,0}, {0,1,-2,4}};
  double rate[4][4] = {{0}, {0,1,2,0}, {0,0,-1,3}, {0,-2,1,1}};
  double metric[4][4] = {{0}}, derivative[4][4];
  double step = 1.0/1024.0;
  MD_MetricRate(basis, rate, derivative);
  for (int i=1; i<=3; i++){
    for (int j=1; j<=3; j++){
      double plus = 0.0, minus = 0.0;
      for (int k=1; k<=3; k++){
        metric[i][j] += basis[i][k]*basis[j][k];
        plus += (basis[i][k]+step*rate[i][k])*(basis[j][k]+step*rate[j][k]);
        minus += (basis[i][k]-step*rate[i][k])*(basis[j][k]-step*rate[j][k]);
      }
      if (derivative[i][j]!=(plus-minus)/(2.0*step)) return 1;
    }
  }

  /* rate^T basis has rows (0,3,-7), (4,-7,6), (4,7,4).
     The squared Frobenius norms of this product and rate are 240 and 21. */
  if (MD_CellSpeedSquared(rate, metric)!=240.0 ||
      MD_CellSpeedSquared(rate, NULL)!=21.0) return 1;
  puts("Cell metric checks passed");
  return 0;
}
