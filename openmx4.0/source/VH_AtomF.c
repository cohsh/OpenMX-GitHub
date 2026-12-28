/**********************************************************************
  VH_AtomF.c:

     VH_AtomF.c is a subroutine to calculate the Hartree potential
     of a free atom specified by "spe".

  Log of VH_AtomF.c:

     22/Nov/2001  Released by T.Ozaki

***********************************************************************/

#include <stdio.h>
#include <math.h>
#include "openmx_common.h"
#include "radial_interpolation.h"

double VH_AtomF(int spe, int N, double x, double r, double *xv, double *rv, double *yv)
{
  if (xv[N-1]<=x) return Spe_Core_Charge[spe]/r;
  if (r<rv[0]) return radial_origin(N, r, rv, yv, 0);
  return radial_log(N, x, r, xv, yv, 0);
}
