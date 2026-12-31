/* Radial part of a projector of the nonlocal pseudopotential. */
#include <stdio.h>
#include "openmx_common.h"
#include "radial_interpolation.h"

double Nonlocal_RadialF(int spe, int l, int so, double R)
{
  const int n = Spe_Num_Mesh_VPS[spe];
  if (Spe_VPS_RV[spe][n-1]<R) return 0.0;
  return radial_table(n, Spe_VPS_List[spe][l+1], R, Spe_VPS_RV[spe], Spe_VNL[so][spe][l], 0);
}
