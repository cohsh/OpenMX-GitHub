/**********************************************************************
  Overlap_NC_Ss2.c:

     Overlap_NC_Ss2.c is a subroutine to make the S^{-1/2} matrix 
     for non-collinear cluster and band calculation, which is distributed 
     over MPI cores according to data distribution of ScaLAPACK.

  Log of Overlap_NC_Ss2.c:

     10/Feb./2019  Released by T. Ozaki

    rule for the transformation of indices

    **** il, jl (na_rows x na_cols) -> ig, jg (n x n) 

    ig = np_rows*nblk*((il)/nblk) + (il)%nblk + ((np_rows+my_prow)%np_rows)*nblk + 1;
    jg = np_cols*nblk*((jl)/nblk) + (jl)%nblk + ((np_cols+my_pcol)%np_cols)*nblk + 1;

    **** ig, jg (n x n) -> il, jl (na_rows x na_cols) 
    
    brow = (ig-1)/nblk;
    bcol = (jg-1)/nblk;
    prow = brow%np_rows;
    pcol = bcol%np_cols;

    if (my_prow==prow && my_pcol==pcol){

      il = (brow/np_rows+1)*nblk+1;
      jl = (bcol/np_cols+1)*nblk+1;

      if(((my_prow+np_rows)%np_rows) >= (brow%np_rows)){

        if(my_prow==prow){
          il = il+(ig-1)%nblk;
        }
        il = il-nblk;
      }

      if(((my_pcol+np_cols)%np_cols) >= (bcol%np_cols)){

        if(my_pcol==pcol){
          jl = jl+(jg-1)%nblk;
        }
        jl = jl-nblk;
      }
    }
    else{

      il = -1; 
      jl = -1;
    }

***********************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include "openmx_common.h"
#include "band_solver.h"

void Overlap_Band_NC_Ss2(dcomplex *Ss, dcomplex *Ss2, MPI_Comm comm)
{
  const SpinorBlock block = {.entries=Ss};
  band_spinor_matrix(BAND_OVERLAP, &block, Ss2, comm);
}
