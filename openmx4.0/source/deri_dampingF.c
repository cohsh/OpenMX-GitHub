/**********************************************************************
  deri_dampingF.c:

     deri_dampingF.c is a subroutine to calculate the derivative of
     a damping function which is used for calculation of nonlocal
     projector matrices.

  Log of deri_dampingF.c:

     16/Oct/2005  Released by T.Ozaki 

***********************************************************************/

#include <stdio.h> 
#include <stdlib.h>
#include <math.h>
#include "openmx_common.h"
#include "projector_damping.h"

double deri_dampingF(double rcut, double r)
{
  return projector_damping(rcut, r).derivative;
}
