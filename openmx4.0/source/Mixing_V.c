#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "mpi.h"
#include "openmx_common.h"
#include "mixing_grid.h"

double Mixing_V(int MD_iter, int SCF_iter, int SCF_iter0)
{
  Grid_History history = {ReVKSk, ImVKSk, Residual_ReVKSk, Residual_ImVKSk, GRID_POTENTIAL};
  double start, end;

  MPI_Barrier(mpi_comm_level1);
  dtime(&start);

  int step = SCF_iter==1 || SCF_iter<Pulay_SCF ? 0 : Grid_Pulay_Step(SCF_iter);
  double scale = Mix_Grid(history, step, SCF_iter!=1, Mixing_weight);
  Grid_Inverse3D(history, Vpot_Grid_B, scale);

  if (SCF_iter0==1) NormRD[0] = 1.0;
  MPI_Barrier(mpi_comm_level1);
  dtime(&end);
  return end-start;
}
