/* Spin constraint for XMCD calculations, originally implemented by S. An. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "openmx_common.h"
#include "mpi.h"
#include "neighbor_pairs.h"

/* Cluster_DFT_NonCol writes the spin components after the total energy.
   A collinear file has no spin vector at this offset. */
static int Read_XMCD_Moment(double moment[3])
{
  char path[sizeof(filepath)+sizeof(xanes_gs_file)];
  int spin;
  snprintf(path,sizeof(path),"%s%s",filepath,xanes_gs_file);
  FILE *file = fopen(path,"rb");
  if (!file) return 0;

  int valid = fseek(file,4*sizeof(int),SEEK_SET)==0 &&
              fread(&spin,sizeof(spin),1,file)==1 && spin==3 &&
              fseek(file,sizeof(double),SEEK_CUR)==0 &&
              fread(moment,sizeof(double),3,file)==3;
  fclose(file);
  return valid && isfinite(moment[0]) && isfinite(moment[1]) && isfinite(moment[2]);
}

double Set_XMCD_penalty(int mode,double *pre_spin_moment,int SCF_iter)
{
  double start,end;
  int rank;
  dtime(&start);
  MPI_Comm_rank(mpi_comm_level1,&rank);

  if (SpinP_switch!=3 || (rank==Host_ID && mode==0 && !Read_XMCD_Moment(pre_spin_moment))){
    if (rank==Host_ID)
      fprintf(stderr,"XMCD requires noncollinear spin and a valid noncollinear ground-state LCAO file.\n");
    MPI_Abort(mpi_comm_level1,EXIT_FAILURE);
    exit(EXIT_FAILURE);
  }
  if (mode==0) MPI_Bcast(pre_spin_moment,3,MPI_DOUBLE,Host_ID,mpi_comm_level1);

  /* Mulliken_Charge supplies the same Cartesian components as the LCAO file.
     Retain the original conversion for the 0.5 eV penalty. */
  const double penalty = 0.5/27.2114;
  const double x = penalty*((SCF_iter>0 ? Total_SpinSx : 0.0)-pre_spin_moment[0]);
  const double y = -penalty*((SCF_iter>0 ? Total_SpinSy : 0.0)-pre_spin_moment[1]);
  const double z = penalty*((SCF_iter>0 ? Total_SpinSz : 0.0)-pre_spin_moment[2]);
  int *atoms,*neighbors;
  int count = Neighbor_Pairs(&atoms,&neighbors);
  double up = 0.0, real = 0.0, imag = 0.0;

  /* The owner of the central atom stores all its overlap blocks, including
     those whose second atom belongs to another rank. */
#pragma omp parallel reduction(+:up,real,imag)
  {
    ForceRange range = Force_Range(count);
    int atom,h;
    while (Next_Neighbor_Pair(&range,atoms,neighbors,&atom,&h,NULL)){
      int g = M2G[atom];
      int rows = Spe_Total_NO[WhatSpecies[g]];
      int cols = Spe_Total_NO[WhatSpecies[natn[g][h]]];
      for (int i=0; i<rows; i++){
        for (int j=0; j<cols; j++){
          double overlap = OLP[0][atom][h][i][j];
          H_XMCD[0][atom][h][i][j] = z*overlap;
          H_XMCD[1][atom][h][i][j] = -z*overlap;
          H_XMCD[2][atom][h][i][j] = x*overlap;
          H_XMCD[3][atom][h][i][j] = y*overlap;
          up += H_XMCD[0][atom][h][i][j];
          real += H_XMCD[2][atom][h][i][j];
          imag += H_XMCD[3][atom][h][i][j];
        }
      }
    }
  }
  free(atoms);
  free(neighbors);

  double local[] = {up,real,imag}, global[3];
  MPI_Reduce(local,global,3,MPI_DOUBLE,MPI_SUM,Host_ID,mpi_comm_level1);
  if (rank==Host_ID && MYID_MPI_COMM_WORLD==Host_ID)
    printf("%f\t%f\t%f\n",global[0],global[1],global[2]);

  dtime(&end);
  return end-start;
}
