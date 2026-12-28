/**********************************************************************
  FT_NLP.c:

     FT_NLP.c is a subroutine to Fourier transform projectors
     of nonlocal potentials.

  Log of FT_NLP.c:

     15/Sep/2002  Released by T.Ozaki

***********************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include "openmx_common.h"
#include "radial_transform.h"

static void rows(RadialTransform *t)
{
  int s = t->species;
  for (int so=0; so<=VPS_j_dependency[s]; ++so) {
    for (int p=1; p<=Spe_Num_RVPS[s]; ++p) {
      double *v = Radial_Samples(t);
      for (int i=0; i<t->count; ++i)
        v[i] = Nonlocal_RadialF(s,p-1,so,t->radius[i]);
      Radial_Row(t,Spe_VPS_List[s][p],Spe_NLRF_Bessel[so][s][p],v,NULL);
    }
  }
}

void FT_NLP(void)
{
  Run_Radial_Transform("<FT_NLP>","non-local projectors",
                       "ftnlp",LINEAR_RADIUS,0,rows);
}
