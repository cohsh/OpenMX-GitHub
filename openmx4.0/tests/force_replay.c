/* Run two force implementations on the same converged density.
   This check covers fixed cells and uncontracted orbitals only. */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <stdint.h>
#include "../source/openmx_common.h"
#include "../source/force_density.h"
#include "../source/force_vna.h"

typedef double CalculateForce(double *****, double ******, double *****, double *****, double *****, double *);
extern CalculateForce __real_Force_With_VNA;
extern double reference_force(double *****, double ******, double *****, double *****, double *****);

static double standalone(double *****kinetic, double ******nl, double *****overlap,
                         double *****density, double *****energy_density, double *unused)
{
  (void)unused;
  return reference_force(kinetic, nl, overlap, density, energy_density);
}

/* Force weights the local projector derivatives in place. Rebuild the
   receiving slot through normal communication on each pass. */
static Type_DS_VNA *snapshot(Type_DS_VNA *image)
{
  if (!ProExpn_VNA || !F_VNA_flag) return NULL;
  size_t width = VNA_Projectors();
  if (!width) return NULL;
  size_t count = 0;
  for (int a=1; a<=Matomnum; a++){
    int g = F_M2G[a];
    size_t rows = ((size_t)FNAN[g]+1)*Spe_Total_CNO[WhatSpecies[g]];
    if (rows>SIZE_MAX-count) MPI_Abort(mpi_comm_level1, 31);
    count += rows;
  }
  int saving = image==NULL;
  if (saving) image = Force_Buffer(count, 3*width*sizeof(*image), 0);
  Type_DS_VNA *row = image;
  for (int a=1; a<=Matomnum; a++){
    int g = F_M2G[a];
    for (int h=0; h<=FNAN[g]; h++){
      for (int i=0; i<Spe_Total_CNO[WhatSpecies[g]]; i++){
        for (int d=1; d<=3; d++){
          Type_DS_VNA *live = DS_VNA[d][a][h][i];
          if (saving) memcpy(row, live, width*sizeof(*live));
          else memcpy(live, row, width*sizeof(*live));
          row += width;
        }
      }
    }
  }
  return image;
}

double __wrap_Force_With_VNA(double *****kinetic, double ******nl, double *****overlap,
                             double *****density, double *****energy_density, double *vna)
{
  if (Cnt_switch || Hub_U_switch || MD_switch || !scf_convergence_flag ||
      core_hole_state_flag || Constraint_NCS_switch || Zeeman_NCS_switch || Zeeman_NCO_switch){
    if (MYID_MPI_COMM_WORLD==Host_ID)
      fprintf(stderr, "Force replay requires a converged, unconstrained single point without orbital optimization, Hubbard U or a core hole.\n");
    MPI_Abort(mpi_comm_level1, 32);
  }
  static int calls;
  const int reverse = calls++%2;
  CalculateForce *run[2] = {standalone, __real_Force_With_VNA};
  double elapsed[2], maximum[2];
  double (*saved)[7] = Force_Buffer((size_t)Matomnum+1, sizeof(*saved), 0);
  Type_DS_VNA *image = snapshot(NULL);
  for (int a=1; a<=Matomnum; a++){
    int g = M2G[a];
    saved[a][6] = time_per_atom[g];
    for (int d=0; d<3; d++){
      saved[a][d] = Gxyz[g][17+d];
      saved[a][3+d] = Gxyz[g][41+d];
    }
  }
  elapsed[reverse] = run[reverse](kinetic, nl, overlap, density, energy_density, vna);
  if (image) snapshot(image);
  free(image);
  for (int a=1; a<=Matomnum; a++){
    int g = M2G[a];
    time_per_atom[g] = saved[a][6];
    for (int d=0; d<3; d++){
      double value = Gxyz[g][17+d];
      Gxyz[g][17+d] = saved[a][d];
      Gxyz[g][41+d] = saved[a][3+d];
      saved[a][d] = value;
    }
  }
  elapsed[!reverse] = run[!reverse](kinetic, nl, overlap, density, energy_density, vna);
  double error = 0;
  for (int a=1; a<=Matomnum; a++){
    int g = M2G[a];
    for (int d=0; d<3; d++){
      double diff = fabs(saved[a][d]-Gxyz[g][17+d]);
      if (!isfinite(diff)) MPI_Abort(mpi_comm_level1, 33);
      if (error<diff) error = diff;
    }
  }
  free(saved);
  MPI_Allreduce(MPI_IN_PLACE, &error, 1, MPI_DOUBLE, MPI_MAX, mpi_comm_level1);
  MPI_Allreduce(elapsed, maximum, 2, MPI_DOUBLE, MPI_MAX, mpi_comm_level1);
  if (MYID_MPI_COMM_WORLD==Host_ID){
    printf("Force replay %s reverse=%d max_delta=%.17g base=%.6f candidate=%.6f\n",
           filename, reverse, error, maximum[0], maximum[1]);
    fflush(stdout);
  }
  if (error>1.0e-9) MPI_Abort(mpi_comm_level1, 34);
  return elapsed[1];
}
