#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include "openmx_common.h"
#include "mpi.h"
#include "mixing_grid.h"



double Mixing_DM(int MD_iter,
                 int SCF_iter,
                 int SCF_iter0,
                 int SucceedReadingDMfile,
                 double ***ReRhok,
                 double ***ImRhok,
                 double **Residual_ReRhok,
                 double **Residual_ImRhok,
                 double *ReVk,
                 double *ImVk,
                 double *ReRhoAtomk,
                 double *ImRhoAtomk)
{
  double TStime,TEtime;

  MPI_Barrier(mpi_comm_level1);
  dtime(&TStime);

  /* In case of rmm-diish or rmm-diisv, then return. */
  if ( Cnt_switch!=1 && (Mixing_switch==5 || Mixing_switch==7) ) return 0.0; 

  /* In case of (rmm-diis || rmm-adiis) && SCF_iter<(Pulay_SCF/2)), then return. */
  if ( Cnt_switch!=1 && SucceedReadingDMfile!=1 
       && (Mixing_switch==1 || Mixing_switch==6) && SCF_iter<=(Pulay_SCF/2) && Solver!=4){

    return 0.0; 
  }

  /* DIIS and GR-Pulay start with a unit-weight step. ADIIS starts
     its energy optimization directly at Pulay_SCF. */
  if (Mixing_switch==0 || Mixing_switch==1 || Mixing_switch==2 || Mixing_switch==6){
    int first = SCF_iter==1 && (Mixing_switch==1 || Mixing_switch==2);
    if (Mixing_switch==0 || (!first && SCF_iter<Pulay_SCF)){
      int initial = Mixing_switch==0 && MD_iter==1 && SCF_iter==1;
      Simple_Mixing_DM(!initial, initial ? 1.0 : Mixing_weight,
                       DM[0], DM[1], DM[2], iDM[0], iDM[1], iDM[2],
                       ResidualDM[2], iResidualDM[2]);
    }
    else{
      int step = first ? 1 : SCF_iter-Pulay_SCF+2;
      if (Mixing_switch==1) DIIS_Mixing_DM(step, ResidualDM, iResidualDM);
      else if (Mixing_switch==2) GR_Pulay_DM(step, ResidualDM);
      else ADIIS_Mixing_DM(step, ResidualDM, iResidualDM);
    }
  }

  else if (Mixing_switch==3 || Mixing_switch==4){
    Grid_History grid = Density_History(ReRhok, ImRhok, Residual_ReRhok, Residual_ImRhok);
    int initial = MD_iter==1 && (SCF_iter==1 ||
                  (Mixing_switch==3 && SCF_iter0==1 && !SucceedReadingDMfile));
    int step = !initial && Mixing_switch==4 && SCF_iter>=Pulay_SCF
             ? Grid_Pulay_Step(SCF_iter) : 0;
    double mix = !initial && Mixing_switch==3 && SCF_iter%30==1
               ? Max_Mixing_weight : Mixing_weight;
    double scale = Mix_Grid(grid, step, !initial, mix);
    Grid_Density_Output(grid, ReVk, ImVk, ReRhoAtomk, ImRhoAtomk, scale);
  }

  /*******************************************************
                       not supported 
  *******************************************************/

  else {
    printf("Mixing_switch=%i is not supported.\n",Mixing_switch);
    MPI_Finalize();
    exit(0);
  }

  /* if SCF_iter0==1, then NormRD[0]=1 */

  if (SCF_iter0==1) NormRD[0] = 1.0;

  MPI_Barrier(mpi_comm_level1);
  dtime(&TEtime);
  return TEtime - TStime;
} 



