/**********************************************************************
  Dr_KumoF.c:

   Dr_KumoF.c is a subroutine to calculate the radial derivative of 
   an interpolated value of yv at x using the "Kumogata" interpolation.

  Log of Dr_KumoF.c:

     26/Feb./2012  Released by T.Ozaki

***********************************************************************/

#include <stdio.h>
#include <math.h>
#include "openmx_common.h"
#include "radial_interpolation.h"

double Dr_KumoF(int N, double x, double r, double *xv, double *rv, double *yv)
{
  if (x<xv[0]) return radial_origin(N, exp(x), rv, yv, 1);
  return radial_log(N, x, r, xv, yv, 1);
}
