/**********************************************************************
  VNAF.c:

     VNAF.c is a subroutine to calculate the neutral atom potential
     of one atom specified by "Gensi".

  Log of VNAF.c:

     22/Nov/2001  Released by T.Ozaki

***********************************************************************/

#include <stdio.h>
#include <math.h>
#include "openmx_common.h"
#include "radial_interpolation.h"

double VNAF(int Gensi, double R)
{
  int n = Spe_Num_Mesh_VPS[Gensi];
  if (Spe_Atom_Cut1[Gensi]<R) return 0.0;
  return radial_table(n, 0, R, Spe_VPS_RV[Gensi], Spe_Vna[Gensi], 0);
}
