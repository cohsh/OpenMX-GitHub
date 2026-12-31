/* Radial part of a primitive basis function. */
#include <stdio.h>
#include "openmx_common.h"
#include "radial_interpolation.h"

double RadialF(int spe, int L, int Mul, double R)
{
  const int n = Spe_Num_Mesh_PAO[spe];
  if (Spe_PAO_RV[spe][n-1]<R) return 0.0;
  return radial_table(n, L, R, Spe_PAO_RV[spe], Spe_PAO_RWF[spe][L][Mul], 0);
}
