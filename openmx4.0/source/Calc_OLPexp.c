/**********************************************************************
  Calc_OLPexp.c:

   Calc_OLPexp.c is a subroutine to calculate overlap integrals 
   with exp(-ib dot r), where b is one of reciprocal vectors
   divided by Kspace_grid1, Kspace_grid2, or Kspace_grid3.  
   The weighted overlap integrals are used to calculate Mmn. 

  Log of Calc_OLPexp.c:

   25/Jan./2026  Released by T.Ozaki 

***********************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include "openmx_common.h"
#include "orbital_integrals.h"
#include "pair_blocks.h"

void Calc_OLPexp( FILE *fp )
{
  const int grid[3] = {Kspace_grid1, Kspace_grid2, Kspace_grid3};

  for (int b=0; b<3; b++){
    double bvector[3], ****blocks[2];
    for (int k=0; k<3; k++) bvector[k] = rtv[b+1][k+1]/(double)grid[b];
    phase_integrals(bvector, 0, blocks);
    write_pair_blocks(fp, 2, blocks);
    free(blocks[0]);
    free(blocks[1]);
  }
}
