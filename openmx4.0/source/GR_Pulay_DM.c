/**********************************************************************
  GR_Pulay_DM.c:
  
     GR_Pulay_DM.c is a subroutine to achieve self-consistent field
     using the guaranteed-reduction Pulay method proposed by D.Bowler.

   Ref:
     D.R.Bowler and M.J.Gillan, Chem.Phys.Lett. 325, 475(2000)

  Log of GR_Pulay_DM.c:

     22/Nov/2001  Released by T.Ozaki

***********************************************************************/

#include <stdio.h>
#include "openmx_common.h"

void GR_Pulay_DM(int SCF_iter, double ******ResidualDM)
{
  Pulay_Mixing_DM(SCF_iter, ResidualDM, iResidualDM, DM_GR_PULAY);
}

/* GR-Pulay uses a different residual correction from ordinary DIIS. */
double GR_Pulay_Weight(double norm)
{
  if (norm>=1.0e-2) return 0.2;
  if (norm>=1.0e-4) return 0.3;
  if (norm>=1.0e-6) return 0.4;
  if (norm>=1.0e-8) return 0.5;
  return 1.0;
}
