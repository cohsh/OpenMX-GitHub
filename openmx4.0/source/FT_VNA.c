/**********************************************************************
  FT_VNA.c:

     FT_VNA.c is a subroutine to Fourier transform VNA potentials

  Log of FT_VNA.c:

     18/May/2004  Released by T. Ozaki

***********************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include "openmx_common.h"
#include "radial_transform.h"

static void rows(RadialTransform *t)
{
  int s = t->species;
  double *v = Radial_Samples(t);
  for (int i=0; i<t->count; ++i) v[i] = VNAF(s,t->radius[i]);
  Radial_Row(t,0,Spe_CrudeVNA_Bessel[s],v,NULL);
}

void FT_VNA(void)
{
  Run_Radial_Transform("<FT_VNA>","VNA potentials",
                       "ftCvna",SQUARED_RADIUS,1,rows);
}
