/**********************************************************************
  FT_ProductPAO.c:

     FT_ProductPAO.c is a subroutine to Fourier transform the
     product of two pseudo atomic orbitals.

  Log of FT_ProductPAO.c:

     18/May/2004  Released by T. Ozaki

***********************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include "openmx_common.h"
#include "radial_transform.h"

static void rows(RadialTransform *t)
{
  int s = t->species;
  for (int left=0; left<=Spe_MaxL_Basis[s]; ++left) {
    for (int a=0; a<Spe_Num_Basis[s][left]; ++a) {
      double *first = Radial_Basis(t,left,a);
      for (int right=left; right<=Spe_MaxL_Basis[s]; ++right) {
        for (int b=0; b<Spe_Num_Basis[s][right]; ++b) {
          double *second = Radial_Basis(t,right,b);
          double **out = Spe_ProductRF_Bessel[s][left][a][right][b];
          for (int l=0; l<=2*right; ++l) Radial_Row(t,l,out[l],first,second);
        }
      }
    }
  }
}

void FT_ProductPAO(void)
{
  Run_Radial_Transform("<FT_ProductPAO>","product of PAOs",
                       "ftProPAO",GAUSS_RADIUS,0,rows);
}
