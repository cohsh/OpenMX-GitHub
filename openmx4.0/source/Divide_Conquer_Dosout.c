/**********************************************************************
  Divide_Conquer_DFT_Dosout.c:

     Divide_Conquer_Dosout.c is a subroutine to set up density of states
     based on a divide and conquer method.

  Log of Divide_Conquer_DFT_Dosout.c:

     10/Oct/2003  Released by T.Ozaki

***********************************************************************/

#include <stdio.h>
#include "openmx_common.h"

/* Iteration zero requests a fresh overlap basis without an SCF cache. */
double Divide_Conquer_Dosout(double *****Hks,
                             double *****ImNL,
                             double ****OLP0)
{
  double band_energy[2], trace_energy[2];
  return Divide_Conquer("dos",0,Hks,ImNL,OLP0,NULL,NULL,band_energy,trace_energy);
}
