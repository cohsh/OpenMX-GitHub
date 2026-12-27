/**********************************************************************
  Set_Hamiltonian.c:

     Set_Hamiltonian.c is a subroutine to make Hamiltonian matrix
     within LDA or GGA.

  Log of Set_Hamiltonian.c:

     24/April/2002  Released by T. Ozaki
     17/April/2013  Modified by A.M. Ito

***********************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include "mpi.h"
#include "openmx_common.h"
#include "lapack_prototypes.h"
#include <omp.h>

#define  measure_time   0

enum { PotentialBlock = 4 };

/* Local orbitals are indexed by the atom grid point. For a remote
   neighbor, the received rows already follow the overlap list. */
typedef struct {
  const int *center, *neighbor, *grid;
  Type_Orbs_Grid **left, **right;
  int rows, cols;
  double **matrix[4];
} PotentialPair;

/* Update independent columns together. Each matrix element visits the
   overlap points in their original order, starting from its existing value. */
static inline void add_potential_block(const PotentialPair *pair, int first, int count)
{
  const Type_Orbs_Grid *left[PotentialBlock], *right[PotentialBlock];
  int grid[PotentialBlock];
  for (int p=0; p<count; p++){
    int point = first+p;
    int center = pair->center[point];
    int neighbor = pair->neighbor ? pair->neighbor[point] : point;
    left[p] = pair->left[center];
    right[p] = pair->right[neighbor];
    grid[p] = pair->grid[center];
  }

  for (int spin=0; spin<=SpinP_switch; spin++){
    double weight[PotentialBlock];
    for (int p=0; p<count; p++) weight[p] = GridVol*Vpot_Grid[spin][grid[p]];

    for (int i=0; i<pair->rows; i++){
      double factor[PotentialBlock];
      for (int p=0; p<count; p++) factor[p] = weight[p]*left[p][i];
      double *row = pair->matrix[spin][i];
#pragma omp simd
      for (int j=0; j<pair->cols; j++){
        double value = row[j];
        for (int p=0; p<count; p++) value += factor[p]*right[p][j];
        row[j] = value;
      }
    }
  }
}

static void integrate_potential(int rank, const int *orbitals, double *****matrix)
{
  /* Keep the cyclic assignment of atom pairs without building two lists
     of indices on every SCF step. Each block belongs to one thread. */
#pragma omp parallel
  {
    const int threads = omp_get_num_threads();
    int h = omp_get_thread_num();
    for (int atom=1; atom<=Matomnum; atom++){
      const int global = M2G[atom];
      const int pairs = FNAN[global]+1;
      for (; h<pairs; h+=threads){
        int points = NumOLG[atom][h];
        if (points==0) continue;
        int neighbor = natn[global][h];
        int local = G2ID[neighbor]==rank;
        PotentialPair pair;
        pair.center = GListTAtoms1[atom][h];
        pair.neighbor = local ? GListTAtoms2[atom][h] : NULL;
        pair.grid = MGridListAtom[atom];
        pair.left = Orbs_Grid[atom];
        pair.right = local ? Orbs_Grid[F_G2M[neighbor]] : Orbs_Grid_FNAN[atom][h];
        pair.rows = orbitals[WhatSpecies[global]];
        pair.cols = orbitals[WhatSpecies[neighbor]];
        for (int spin=0; spin<=SpinP_switch; spin++) pair.matrix[spin] = matrix[spin][atom][h];

        int first = 0;
        for (; first<=points-PotentialBlock; first+=PotentialBlock)
          add_potential_block(&pair, first, PotentialBlock);
        for (; first<points; first++) add_potential_block(&pair, first, 1);
      }
      /* Offset of this thread's next pair relative to the next atom. */
      h -= pairs;
    }
  }
}

double Set_Hamiltonian(char *mode,
                       int MD_iter,
                       int SCF_iter,
                       int SCF_iter0,
                       int TRAN_Poisson_flag2,
                       int SucceedReadingDMfile,
                       int Cnt_kind,
                       double *****H0,
                       double *****HNL,
                       double *****CDM,
		       double *****H)
{
  /***************************************************************
      Cnt_kind
        0:  Uncontracted Hamiltonian    
        1:  Contracted Hamiltonian    
  ***************************************************************/

  int Mc_AN,Gc_AN,h_AN,Gh_AN;
  int i,j,Cwan,Hwan,spin,XC_P_switch;
  double TStime,TEtime;
  int myid;
  double time0,time1,time2;

  MPI_Comm_rank(mpi_comm_level1,&myid);
  MPI_Barrier(mpi_comm_level1);
  dtime(&TStime);

  if (MYID_MPI_COMM_WORLD==Host_ID && myid==Host_ID 
      && strcasecmp(mode,"stdout")==0 && 0<level_stdout ){
    printf("<Set_Hamiltonian>  Hamiltonian matrix for VNA+dVH+Vxc...\n");fflush(stdout);
  }

  /*****************************************************
                adding H0+HNL+(HCH) to H 
  *****************************************************/

  if(measure_time) dtime(&time1);

  /* spin non-collinear */

  if (SpinP_switch==3){
    for (Mc_AN=1; Mc_AN<=Matomnum; Mc_AN++){
      Gc_AN = M2G[Mc_AN];    
      Cwan = WhatSpecies[Gc_AN];
      for (h_AN=0; h_AN<=FNAN[Gc_AN]; h_AN++){
        Gh_AN = natn[Gc_AN][h_AN];

        Hwan = WhatSpecies[Gh_AN];
        for (i=0; i<Spe_Total_NO[Cwan]; i++){
          for (j=0; j<Spe_Total_NO[Hwan]; j++){

            if (ProExpn_VNA==0){
              H[0][Mc_AN][h_AN][i][j] = F_Kin_flag*H0[0][Mc_AN][h_AN][i][j]
 	                              + F_NL_flag*HNL[0][Mc_AN][h_AN][i][j];
              H[1][Mc_AN][h_AN][i][j] = F_Kin_flag*H0[0][Mc_AN][h_AN][i][j]
		                      + F_NL_flag*HNL[1][Mc_AN][h_AN][i][j];
              H[2][Mc_AN][h_AN][i][j] = F_NL_flag*HNL[2][Mc_AN][h_AN][i][j];
              H[3][Mc_AN][h_AN][i][j] = 0.0;
	    }
            else{
              H[0][Mc_AN][h_AN][i][j] = F_Kin_flag*H0[0][Mc_AN][h_AN][i][j]
	 	                      + F_VNA_flag*HVNA[Mc_AN][h_AN][i][j]
		                      + F_NL_flag*HNL[0][Mc_AN][h_AN][i][j];
              H[1][Mc_AN][h_AN][i][j] = F_Kin_flag*H0[0][Mc_AN][h_AN][i][j]
		                      + F_VNA_flag*HVNA[Mc_AN][h_AN][i][j]
		                      + F_NL_flag*HNL[1][Mc_AN][h_AN][i][j];
              H[2][Mc_AN][h_AN][i][j] = F_NL_flag*HNL[2][Mc_AN][h_AN][i][j];
              H[3][Mc_AN][h_AN][i][j] = 0.0;
            }

            /* Effective Hubbard Hamiltonain --- added by MJ */

	    if (  (Hub_U_switch==1 || 1<=Constraint_NCS_switch || Zeeman_NCS_switch==1 || Zeeman_NCO_switch==1) 
                 && F_U_flag==1 && 2<=SCF_iter
              ){

	      H[0][Mc_AN][h_AN][i][j] += H_Hub[0][Mc_AN][h_AN][i][j];
	      H[1][Mc_AN][h_AN][i][j] += H_Hub[1][Mc_AN][h_AN][i][j];
	      H[2][Mc_AN][h_AN][i][j] += H_Hub[2][Mc_AN][h_AN][i][j];
	    }

	    /* core hole Hamiltonian */

	    if (core_hole_state_flag==1){
	      H[0][Mc_AN][h_AN][i][j] += HCH[0][Mc_AN][h_AN][i][j];
	      H[1][Mc_AN][h_AN][i][j] += HCH[1][Mc_AN][h_AN][i][j];
	      H[2][Mc_AN][h_AN][i][j] += HCH[2][Mc_AN][h_AN][i][j];
	    }

	    if (xmcd_calc==1){
	      H[0][Mc_AN][h_AN][i][j] += H_XMCD[0][Mc_AN][h_AN][i][j];
	      H[1][Mc_AN][h_AN][i][j] += H_XMCD[1][Mc_AN][h_AN][i][j];
	      H[2][Mc_AN][h_AN][i][j] += H_XMCD[2][Mc_AN][h_AN][i][j];
	      H[3][Mc_AN][h_AN][i][j] += H_XMCD[3][Mc_AN][h_AN][i][j];
	    }

          }
        }
      }
    }
  }

  /* spin collinear */

  else{

    for (Mc_AN=1; Mc_AN<=Matomnum; Mc_AN++){
      Gc_AN = M2G[Mc_AN];    
      Cwan = WhatSpecies[Gc_AN];
      for (h_AN=0; h_AN<=FNAN[Gc_AN]; h_AN++){
        Gh_AN = natn[Gc_AN][h_AN];
        Hwan = WhatSpecies[Gh_AN];
        for (i=0; i<Spe_Total_NO[Cwan]; i++){
          for (j=0; j<Spe_Total_NO[Hwan]; j++){
            for (spin=0; spin<=SpinP_switch; spin++){

              if (ProExpn_VNA==0){
                H[spin][Mc_AN][h_AN][i][j] = F_Kin_flag*H0[0][Mc_AN][h_AN][i][j]
		                           + F_NL_flag*HNL[spin][Mc_AN][h_AN][i][j];
	      }
              else{
                H[spin][Mc_AN][h_AN][i][j] = F_Kin_flag*H0[0][Mc_AN][h_AN][i][j]
		                           + F_VNA_flag*HVNA[Mc_AN][h_AN][i][j]
		                           + F_NL_flag*HNL[spin][Mc_AN][h_AN][i][j];
              }

	      /* Effective Hubbard Hamiltonian --- added by MJ */
	      if ( (Hub_U_switch==1 || 1<=Constraint_NCS_switch) && F_U_flag==1 && 2<=SCF_iter ){
		H[spin][Mc_AN][h_AN][i][j] += H_Hub[spin][Mc_AN][h_AN][i][j];
	      }

	      /* core hole Hamiltonian */
	      if (core_hole_state_flag==1){
		H[spin][Mc_AN][h_AN][i][j] += HCH[spin][Mc_AN][h_AN][i][j];
	      }
            }
          }
        }
      }
    }

  }

  if(measure_time){ 
    dtime(&time2);
    printf("myid=%4d Time1=%18.10f\n",myid,time2-time1);fflush(stdout);
  }

  if (Cnt_kind==1) {
    Contract_Hamiltonian( H, CntH, OLP, CntOLP );
    if (SO_switch==1) Contract_iHNL(iHNL,iCntHNL);
  }

  /*****************************************************
   calculation of Vpot;
  *****************************************************/

  if (measure_time) dtime(&time1);

  XC_P_switch = 1;
  Set_Vpot(MD_iter,SCF_iter,SCF_iter0,TRAN_Poisson_flag2,XC_P_switch);

  if(measure_time){ 
    dtime(&time2);
    printf("myid=%4d Time2=%18.10f\n",myid,time2-time1);fflush(stdout);
  }

  /*****************************************************
   calculation of matrix elements for dVH + Vxc (+ VNA)
  *****************************************************/

  if (measure_time) dtime(&time1);
  integrate_potential(myid, Cnt_kind ? Spe_Total_CNO : Spe_Total_NO,
                      Cnt_kind ? CntH : H);
  if (measure_time){
    dtime(&time2);
    printf("myid=%4d Time4=%.10e\n",myid,time2-time1);
    fflush(stdout);
  }

  /* for time */
  if (measure_time) dtime(&time1);
  MPI_Barrier(mpi_comm_level1);
  if(measure_time) {
    dtime(&time2);
    printf("myid=%4d Time Barrier=%18.10f\n",myid,time2-time1);
    fflush(stdout);
  }

  dtime(&TEtime);
  time0 = TEtime - TStime;
  return time0;
}
