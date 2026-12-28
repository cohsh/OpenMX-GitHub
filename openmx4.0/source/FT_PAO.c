/**********************************************************************
  FT_PAO.c:

     FT_PAO.c is a subroutine to Fourier transform pseudo atomic 
     orbitals.

  Log of FT_PAO.c:

     15/Sep/2002  Released by T. Ozaki

***********************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include "openmx_common.h"
#include "radial_transform.h"

static void rows(RadialTransform *t)
{
  int s = t->species;
  for (int l=0; l<=Spe_MaxL_Basis[s]; ++l)
    for (int a=0; a<Spe_Num_Basis[s][l]; ++a)
      Radial_Row(t,l,Spe_RF_Bessel[s][l][a],Radial_Basis(t,l,a),NULL);
}

void FT_PAO(void)
{
  Run_Radial_Transform("<FT_PAO>","pseudo atomic orbitals",
                       "ftpao",LINEAR_RADIUS,1,rows);
}
