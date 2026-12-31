/**********************************************************************
  Dr_VNAF.c:

     Dr_VNAF.c is a subroutine to calculate the derivative, with
     respect to R, of neutral atom potential of one atom specified
     by "Gensi".

  Log of Dr_VNAF.c:

     22/Nov/2001  Released by T.Ozaki

***********************************************************************/

#include <stdio.h>
#include <math.h>
#include "openmx_common.h"
#include "radial_interpolation.h"

double Dr_VNAF(int Gensi, double R)
{
  int n = Spe_Num_Mesh_VPS[Gensi];
  if (Spe_VPS_RV[Gensi][n-1]<R) return 0.0;
  return radial_table(n, 0, R, Spe_VPS_RV[Gensi], Spe_Vna[Gensi], 1);
}
