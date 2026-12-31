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
#include "mpi.h"
#include "openmx_common.h"
#include "lapack_prototypes.h"
#include <omp.h>
#include "cpu_dispatch.h"
#include "grid_orbitals.h"
#include "grid_device.h"
#include "openmx_profile.h"

/* Integrate the potential for one pair and all spin channels. The sum has
   a row of neighbor orbitals for each spin and central orbital. */
OPENMX_AVX2
static void integrate_pair(int atom, GridOrbitals left, GridOrbitals right,
                           int points, double *work, double *sum)
{
  const int spins = SpinP_switch+1, *grid = MGridListAtom[atom];
  int cols = right.count, width = spins*left.count;
  const int block = grid_block_points(width+cols);
  double *packed = work+(size_t)block*width, one = 1.0;
  for (int k=0; k<width*cols; k++) sum[k] = 0.0;

  for (int first=0; first<points; first+=block){
    int count = grid_block_size(first, points, block);
    double *row = work;
    for (int p=first; p<first+count; p++){
      const int point = left.indices[p];
      const Type_Orbs_Grid *values = left.values[point];
      for (int spin=0; spin<spins; spin++, row+=left.count){
        const double weight = GridVol*Vpot_Grid[spin][grid[point]];
        for (int i=0; i<left.count; i++) row[i] = weight*values[i];
      }
    }
    pack_orbitals(packed, right, first, count);
    F77_NAME(dgemm,DGEMM)("N","T",&cols,&width,&count,&one,packed,&cols,
                          work,&width,&one,sum,&cols);
  }
}

static void integrate_potential(int rank, const int *orbitals, SpinBlocks matrix)
{
#ifdef OPENMX_CUDA_GRID
  if (grid_device_potential(matrix)) return;
#endif
  const int spins = SpinP_switch+1;
  const size_t size = List_YOUSO[7];
  /* Keep the cyclic assignment of atom pairs without building two lists
     of indices on every SCF step. Each block belongs to one thread. */
#pragma omp parallel
  {
    const int threads = omp_get_num_threads();
    int h = omp_get_thread_num();
    double *work = grid_workspace((spins+1)*size), *sum = grid_workspace(spins*size*size);
    for (int atom=1; atom<=Matomnum; atom++){
      const int global = M2G[atom];
      const int pairs = FNAN[global]+1;
      for (; h<pairs; h+=threads){
        int points = NumOLG[atom][h];
        if (points==0) continue;
        GridOrbitals left = grid_center(atom, h, 0, orbitals[WhatSpecies[global]]);
        GridOrbitals right = grid_neighbor(rank, atom, h, 0, orbitals[WhatSpecies[natn[global][h]]]);
        integrate_pair(atom, left, right, points, work, sum);

        const double *value = sum;
        for (int spin=0; spin<spins; spin++)
          for (int i=0; i<left.count; i++, value+=right.count)
            for (int j=0; j<right.count; j++) matrix[spin][atom][h][i][j] += value[j];
      }
      /* Offset of this thread's next pair relative to the next atom. */
      h -= pairs;
    }
    free(sum);
    free(work);
  }
}

/* The kinetic and neutral-atom terms are spin diagonal. The fourth
   noncollinear component has no real nonlocal or Hubbard contribution. */
static void initialize_hamiltonian(int iteration, SpinBlocks kinetic,
                                   SpinBlocks nonlocal, SpinBlocks matrix)
{
  const int nc = SpinP_switch==3;
  const int components = nc ? 3 : SpinP_switch+1;
  /* Effective Hubbard Hamiltonian, originally added by MJ. */
  const int zeeman = nc && (Zeeman_NCS_switch==1 || Zeeman_NCO_switch==1);
  const int hubbard = F_U_flag==1 && iteration>=2 &&
                      (Hub_U_switch==1 || Constraint_NCS_switch>=1 || zeeman);

  for (int atom=1; atom<=Matomnum; atom++){
    int global = M2G[atom];
    int rows = Spe_Total_NO[WhatSpecies[global]];
    for (int h=0; h<=FNAN[global]; h++){
      int cols = Spe_Total_NO[WhatSpecies[natn[global][h]]];
      for (int i=0; i<rows; i++){
        for (int j=0; j<cols; j++){
          double diagonal = F_Kin_flag*kinetic[0][atom][h][i][j];
          if (ProExpn_VNA!=0) diagonal += F_VNA_flag*HVNA[atom][h][i][j];
          for (int spin=0; spin<components; spin++){
            double value = F_NL_flag*nonlocal[spin][atom][h][i][j];
            if (spin<2) value = diagonal+value;
            if (hubbard) value += H_Hub[spin][atom][h][i][j];
            if (core_hole_state_flag==1) value += HCH[spin][atom][h][i][j];
            matrix[spin][atom][h][i][j] = value;
          }
          if (nc){
            matrix[3][atom][h][i][j] = 0.0;
            if (xmcd_calc==1){
              for (int spin=0; spin<4; spin++)
                matrix[spin][atom][h][i][j] += H_XMCD[spin][atom][h][i][j];
            }
          }
        }
      }
    }
  }
}

static double synchronized_time(enum ProfileKernel barrier)
{
  double now;
  OpenMX_ProfileBarrier(barrier);
  dtime(&now);
  return now;
}

double Set_Hamiltonian(char *mode,
                       int MD_iter,
                       int SCF_iter,
                       int SCF_iter0,
                       int TRAN_Poisson_flag2,
                       int SucceedReadingDMfile,
                       int Cnt_kind,
                       SpinBlocks H0,
                       SpinBlocks HNL,
                       SpinBlocks CDM,
                       SpinBlocks H)
{
  /***************************************************************
      Cnt_kind
        0:  Uncontracted Hamiltonian
        1:  Contracted Hamiltonian
  ***************************************************************/

  int myid;

  MPI_Comm_rank(mpi_comm_level1,&myid);
  const double start = synchronized_time(PROFILE_HAMILTONIAN_ENTRY);

  if (MYID_MPI_COMM_WORLD==Host_ID && myid==Host_ID
      && strcasecmp(mode,"stdout")==0 && 0<level_stdout ){
    printf("<Set_Hamiltonian>  Hamiltonian matrix for VNA+dVH+Vxc...\n");fflush(stdout);
  }

  double timer = OpenMX_StartTimer(0);
  initialize_hamiltonian(SCF_iter, H0, HNL, H);

  if (Cnt_kind==1) {
    Contract_Hamiltonian( H, CntH, OLP, CntOLP );
    if (SO_switch==1) Contract_iHNL(iHNL,iCntHNL);
  }

  /*****************************************************
   calculation of Vpot;
  *****************************************************/

  OpenMX_StopTimer(PROFILE_HAMILTONIAN_SETUP, timer, 0);
  timer = OpenMX_StartTimer(0);
  const int XC_P_switch = 1;
  Set_Vpot(MD_iter,SCF_iter,SCF_iter0,TRAN_Poisson_flag2,XC_P_switch);

  /*****************************************************
   calculation of matrix elements for dVH + Vxc (+ VNA)
  *****************************************************/

  OpenMX_StopTimer(PROFILE_HAMILTONIAN_POTENTIAL, timer, 0);
  timer = OpenMX_StartTimer(0);
  integrate_potential(myid, Cnt_kind ? Spe_Total_CNO : Spe_Total_NO,
                      Cnt_kind ? CntH : H);

  OpenMX_StopTimer(PROFILE_HAMILTONIAN_INTEGRATE, timer, 0);
  return synchronized_time(PROFILE_HAMILTONIAN_EXIT) - start;
}
