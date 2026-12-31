/**********************************************************************
  PhiF.c:

    PhiF.c is a subroutine to calculate the value of a radial function  
    at R.

  Log of PhiF.c:

     7/Apr/2004  Released by T.Ozaki

***********************************************************************/

#include "radial_interpolation.h"

double PhiF(double R, double *phi0, double *MRV, int Grid_Num)
{
  if (MRV[Grid_Num-1]<R) return 0.0;
  return radial_table(Grid_Num, 0, R, MRV, phi0, 0);
}
