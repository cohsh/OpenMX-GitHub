/* Check a skew cell with shear using finite differences and a factored norm. */
#include <math.h>
#include <stdio.h>
#include "../source/openmx_common.h"
#include "../source/md_cell.h"

static int check_coordinates(double basis[4][4])
{
  /* Dual rows of the skew test cell, scaled by its determinant. */
  const double dual[4][4] = {{0}, {0,12,-4,-5}, {0,2,7,3}, {0,-3,1,7}};
  const double origin[4] = {0,1,-2,0.5}, frac[4] = {0,0.25,-0.5,1.25};
  double xyz[3], back[4];
  for (int i=1; i<=3; i++){
    for (int j=1; j<=3; j++){
      tv[i][j] = basis[i][j];
      rtv[i][j] = 2.0*PI*dual[i][j]/23.0;
    }
  }
  Cell_Cartesian(frac, origin, xyz);
  if (xyz[0]!=2.25 || xyz[1]!=-6.25 || xyz[2]!=5.75) return 1;
  Cell_Fractional(xyz, origin, back);
  for (int i=1; i<=3; i++)
    if (!(fabs(back[i]-frac[i])<1.0e-14)) return 1;

  double coords[4], *positions[] = {NULL, coords}, *fractions[] = {NULL, back};
  Cell_Cartesian(frac, NULL, coords+1);
  Gxyz = positions;
  Cell_Gxyz = fractions;
  Cell_Output_Fractional(1);
  Gxyz = Cell_Gxyz = NULL;
  if (!(fabs(back[1]-0.25)<1.0e-14 && fabs(back[2]-0.5)<1.0e-14
        && fabs(back[3]-0.25)<1.0e-14)) return 1;
  return Cell_Image_Shift(1.0, 0.0)!=0 || Cell_Image_Shift(2.0, 0.0)!=-2
      || Cell_Image_Shift(-1.0, 0.0)!=2 || Cell_Image_Shift(-1.0, -1.0)!=0
      || Cell_Image_Shift(-0.5e-13, -1.0e-13)!=0 || Cell_Image_Shift(-0.5e-13, 0.0)!=1;
}

int main(void)
{
  double basis[4][4] = {{0}, {0,2,-1,1}, {0,1,3,0}, {0,1,-2,4}};
  double rate[4][4] = {{0}, {0,1,2,0}, {0,0,-1,3}, {0,-2,1,1}};
  double metric[4][4] = {{0}}, derivative[4][4];
  double step = 1.0/1024.0;
  if (check_coordinates(basis)) return 1;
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
