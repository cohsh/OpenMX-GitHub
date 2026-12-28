/**********************************************************************
  RF_BesselF.c:

     RF_BesselF.c is a subroutine to calculate radial part of PAO of 
     atom specified by "Gensi" in k-space.

  Log of RF_BesselF.c:

     22/Nov/2001  Released by T.Ozaki

***********************************************************************/

#include <stdio.h>
#include "openmx_common.h"
#include "radial_interpolation.h"

double RF_BesselF(int Gensi, int GL, int Mul, double R)
{
  return radial_momentum(Ngrid_NormK,R,NormK,Spe_RF_Bessel[Gensi][GL][Mul],0);
}
