/**********************************************************************
  FT_ProExpn_VNA.c:

     FT_ProExpn_VNA.c is a subroutine to Fourier transform
     VNA separable projectors.

  Log of FT_ProExpn_VNA.c:

     7/Apr/2004  Released by T.Ozaki

***********************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include "openmx_common.h"
#include "radial_transform.h"

static void rows(RadialTransform *t)
{
  int s = t->species;
  for (int l=0; l<=List_YOUSO[35]; ++l) {
    for (int a=0; a<List_YOUSO[34]; ++a) {
      double *v = Radial_Samples(t);
      for (int i=0; i<t->count; ++i)
        v[i] = PhiF(t->radius[i],Projector_VNA[s][l][a],Spe_VPS_RV[s],Spe_Num_Mesh_VPS[s]);
      Radial_Row(t,l,Spe_VNA_Bessel[s][l][a],v,NULL);
    }
  }
}

void FT_ProExpn_VNA(void)
{
  Run_Radial_Transform("<FT_ProExpn_VNA>","VNA separable projectors",
                       "ftPEvna",GAUSS_RADIUS,0,rows);
}
