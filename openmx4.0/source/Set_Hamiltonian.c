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

/* Spin, local atom, neighbor, row and column. */
typedef double *****SpinBlocks;

enum { PotentialBlock = 8 };

typedef struct {
  GridOrbitals left, right;
  const int *grid;
  int rows, cols;
  double **matrix[4];
} PotentialPair;

/* Adjacent rows reuse the same neighbor orbitals. Keep the original
   order of the grid points in each matrix element. */
OPENMX_INLINE void update_rows(const PotentialPair *pair, int spin, int first,
                               int rows, int count, const double *weight,
                               const Type_Orbs_Grid *const *left,
                               const double right[][pair->cols])
{
  double factor[2][PotentialBlock];
  for (int r=0; r<rows; r++)
    for (int p=0; p<count; p++) factor[r][p] = weight[p]*left[p][first+r];

  double **matrix = pair->matrix[spin]+first;
#pragma omp simd
  for (int j=0; j<pair->cols; j++){
    double value[2];
    for (int r=0; r<rows; r++) value[r] = matrix[r][j];
    for (int p=0; p<count; p++)
      for (int r=0; r<rows; r++) value[r] += factor[r][p]*right[p][j];
    for (int r=0; r<rows; r++) matrix[r][j] = value[r];
  }
}

OPENMX_INLINE void add_potential_block(const PotentialPair *pair, int first, int count)
{
  const Type_Orbs_Grid *left[PotentialBlock];
  double right[PotentialBlock][pair->cols];
  int grid[PotentialBlock];
  for (int p=0; p<count; p++){
    int point = first+p;
    left[p] = grid_row(pair->left, point);
    grid[p] = pair->grid[grid_point(pair->left, point)];
    /* Convert each orbital once for all rows and spin channels. */
    const Type_Orbs_Grid *values = grid_row(pair->right, point);
    for (int j=0; j<pair->cols; j++) right[p][j] = values[j];
  }

  for (int spin=0; spin<=SpinP_switch; spin++){
    double weight[PotentialBlock];
    for (int p=0; p<count; p++) weight[p] = GridVol*Vpot_Grid[spin][grid[p]];

    int i = 0;
    for (; i+1<pair->rows; i+=2)
      update_rows(pair, spin, i, 2, count, weight, left, right);
    if (i<pair->rows)
      update_rows(pair, spin, i, 1, count, weight, left, right);
  }
}

OPENMX_AVX2
static void integrate_pair(const PotentialPair *pair, int points)
{
  int first = 0;
  for (; first<=points-PotentialBlock; first+=PotentialBlock)
    add_potential_block(pair, first, PotentialBlock);
  for (; first<points; first++) add_potential_block(pair, first, 1);
}

static void integrate_potential(int rank, const int *orbitals, SpinBlocks matrix)
{
#ifdef OPENMX_CUDA_GRID
  if (grid_device_potential(matrix)) return;
#endif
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
        PotentialPair pair;
        pair.left = (GridOrbitals){Orbs_Grid[atom], GListTAtoms1[atom][h]};
        pair.right = grid_neighbor(rank, atom, h, neighbor, 0);
        pair.grid = MGridListAtom[atom];
        pair.rows = orbitals[WhatSpecies[global]];
        pair.cols = orbitals[WhatSpecies[neighbor]];
        for (int spin=0; spin<=SpinP_switch; spin++) pair.matrix[spin] = matrix[spin][atom][h];

        integrate_pair(&pair, points);
      }
      /* Offset of this thread's next pair relative to the next atom. */
      h -= pairs;
    }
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
