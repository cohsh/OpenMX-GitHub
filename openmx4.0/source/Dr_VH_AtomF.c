/**********************************************************************
  Dr_VH_AtomF.c:

     Dr_VH_AtomF.c is a subroutine to calculate the radial derivative 
     of the Hartree potential of a free atom specified by "spe".

  Log of Dr_VH_AtomF.c:

     22/Nov/2001  Released by T.Ozaki

***********************************************************************/

#include <stdio.h>
#include <math.h>
#include "openmx_common.h"
#include "radial_interpolation.h"

double Dr_VH_AtomF(int spe, int N, double x, double r, double *xv, double *rv, double *yv)
{
  if (xv[N-1]<=x) return -Spe_Core_Charge[spe]/r/r;
  if (r<Spe_VPS_RV[spe][0]) return radial_origin(N, r, rv, yv, 1);
  return radial_log(N, x, r, xv, yv, 1);
}
