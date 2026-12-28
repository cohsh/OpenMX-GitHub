/**********************************************************************
  KumoF.c:

     KumoF.c is a subroutine to calculate an interpolated value of yv
     at x using the "Kumogata" interpolation.

  Log of KumoF.c:

     26/Feb./2012  Released by T. Ozaki

***********************************************************************/

#include <stdio.h>
#include <math.h>
#include "openmx_common.h"
#include "radial_interpolation.h"

double KumoF(int N, double x, double *xv, double *rv, double *yv)
{
  if (x<xv[0]) return radial_origin(N, exp(x), rv, yv, 0);
  return radial_log(N, x, 1.0, xv, yv, 0);
}
