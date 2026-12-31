/* Grid contributions to atomic forces and the stress tensor. */
#include <stdio.h>
#include <stdlib.h>
#include <omp.h>
#include "openmx_common.h"
#include "force_density.h"
#include "cpu_dispatch.h"
#include "grid_orbitals.h"
#include "grid_potential.h"
#include "atom_grid.h"

/* Use the CA-LDA energy for Total_Energy and its potential for the
   derivatives. Only the latter need the B-to-C grid exchange. */
void Prepare_Reference_Grid(int derivative)
{
  for (int point=0; point<My_NumGridB_AB; point++){
    double density = ADensity_Grid_B[point]+ADensity_Grid_B[point];
    if (PCC_switch==1)
      density += PCCDensity_Grid_B[0][point]+PCCDensity_Grid_B[1][point];
    RefVxc_Grid_B[point] = XC_Ceperly_Alder(density, derivative);
  }
  if (derivative){
    Data_Grid_Copy_B2C_1(RefVxc_Grid_B, RefVxc_Grid);
    Data_Grid_Copy_B2C_1(dVHart_Grid_B, dVHart_Grid);
    Data_Grid_Copy_B2C_2(Vxc_Grid_B, Vxc_Grid);
    Data_Grid_Copy_B2C_2(Density_Grid_B, Density_Grid);
  }
}

/* Include the spin multiplicity and the sign of the imaginary channel.
   Points outside the local potential grid have zero weight. */
static inline void derivative_potential(int point, double *v)
{
  if (point<0){
    for (int s=0; s<=SpinP_switch; s++) v[s] = 0.0;
    return;
  }
  for (int s=0; s<=SpinP_switch; s++){
    double scale = SpinP_switch==0 ? 4.0 : (s<2 ? 2.0 : (s==2 ? 4.0 : -4.0));
    v[s] = scale*grid_potential(s, point, dVHart_Grid, Vxc_Grid[s], VNA_Grid, VEF_Grid);
  }
}

/* Contract the gradient of the central orbitals with the neighbor orbitals
   of one pair and the potential. The strain derivative is the negative
   outer product with the displacement from the central atom. */
OPENMX_AVX2
static void contract_gradient(int rank, int atom, int h, const double *gradient,
                              const double *potential, double (*offset)[3],
                              double *matrix, double *work, double *sum)
{
  const int channels = SpinP_switch+1, overlaps = NumOLG[atom][h];
  const int neighbor = natn[M2G[atom]][h], cols = Spe_Total_CNO[WhatSpecies[neighbor]];
  const int rows = Spe_Total_CNO[WhatSpecies[M2G[atom]]], width = channels*rows;
  const int block = grid_block_points(width+cols), *center = GListTAtoms1[atom][h];
  GridOrbitals right = grid_neighbor(rank, atom, h, 0, cols);
  for (int s=0; s<channels; s++)
    for (int i=0; i<rows; i++)
      for (int j=0; j<cols; j++) matrix[j*width+s*rows+i] = DM[0][s][atom][h][i][j];

  for (int first=0; first<overlaps; first+=block){
    const int count = grid_block_size(first, overlaps, block);
    multiply_orbitals(work, matrix, width, right, first, count, work+(size_t)block*width);
    for (int q=first; q<first+count; q++){
      const int point = center[q];
      const double *orbital = gradient+(size_t)3*rows*point;
      double local[3] = {0.0, 0.0, 0.0};
      for (int s=0; s<channels; s++){
        const double *product = work+(size_t)(q-first)*width+s*rows;
        const double v = potential[channels*point+s];
        for (int axis=0; axis<3; axis++){
          double dot = 0.0;
#pragma omp simd reduction(+:dot)
          for (int i=0; i<rows; i++) dot += orbital[axis*rows+i]*product[i];
          local[axis] += dot*v;
        }
      }
      for (int axis=0; axis<3; axis++){
        if (!offset) sum[axis] += local[axis];
        else
          for (int k=0; k<3; k++) sum[3*axis+k] -= offset[point][k]*local[axis];
      }
    }
  }
}

/* Pass a rank-local stress tensor for the strain derivative.
   The force path updates the owning atoms directly. */
void Integrate_Grid_Gradient(int rank, double *stress, int report_times)
{
  if (!Matomnum || !Max_GridN_Atom || !Max_NumOLG) return;
  const size_t orbitals = List_YOUSO[7], points = Max_GridN_Atom;
  const int channels = SpinP_switch+1, components = stress ? 9 : 3;
  double *gradient = Force_Buffer(points, 3*orbitals*sizeof(*gradient), 0);
  double *potential = Force_Buffer(points, channels*sizeof(*potential), 0);
  double (*offset)[3] = stress ? Force_Buffer(points, sizeof(*offset), 0) : NULL;
  double (*terms)[9] = NULL;

#pragma omp parallel
  {
    struct WORK_DORBITAL work;
    Get_dOrbitals_init(&work);
    double *values = Force_Buffer(orbitals, sizeof(*values), 0);
    double *matrix = grid_workspace(channels*orbitals*orbitals);
    double *block = grid_workspace((channels+1)*orbitals);
    double time1=0.0, time2=0.0, start, middle, finish;

    for (int atom=1; atom<=Matomnum; atom++){
      const int global = M2G[atom], species = WhatSpecies[global], last = FNAN[global];
      const int rows = Spe_Total_CNO[species];
      if (report_times) dtime(&start);
#pragma omp single
      terms = Force_Buffer(last+1, sizeof(*terms), 1);
#pragma omp for
      for (int p=0; p<GridN_Atom[global]; p++){
        double local[3], *d = stress ? offset[p] : local, *chi[4] = {values};
        for (int axis=0; axis<3; axis++) chi[axis+1] = gradient+(3*(size_t)p+axis)*rows;
        atom_grid_displacement(atom,p,d);
        if (Cnt_switch==0) Get_dOrbitals_work(species,d[0],d[1],d[2],chi,work);
        else Get_Cnt_dOrbitals(atom,d[0],d[1],d[2],chi);
        derivative_potential(MGridListAtom[atom][p], potential+channels*p);
      }
      if (report_times){
        dtime(&middle);
        time1 += middle-start;
      }

      /* Each pair belongs to one thread. Add the pairs in their own order. */
#pragma omp for schedule(dynamic)
      for (int h=0; h<=last; h++)
        contract_gradient(rank, atom, h, gradient, potential, offset, matrix, block, terms[h]);

#pragma omp single
      {
        double sum[9] = {0.0};
        for (int h=0; h<=last; h++)
          for (int k=0; k<components; k++) sum[k] += terms[h][k];
        free(terms);
        if (stress)
          for (int k=0; k<components; k++) stress[k] += sum[k]*GridVol;
        else {
          for (int k=0; k<components; k++) Gxyz[global][17+k] += sum[k]*GridVol;
          if (level_stdout>=2){
            printf("<Force>  force(3) myid=%d  Mc_AN=%d Gc_AN=%d", rank, atom, global);
            for (int k=0; k<components; k++) printf("  %.16e", sum[k]*GridVol);
            printf("\n");
            fflush(stdout);
          }
        }
      }
      if (report_times){
        dtime(&finish);
        time2 += finish-middle;
      }
    }
    if (report_times){
#pragma omp master
      printf("<%s>  %s(3) myid=%2d  time1, 2 = %lf [s], %lf [s]\n",
             stress ? "Stress" : "Force", stress ? "stress" : "force", rank, time1, time2);
    }
    free(block);
    free(matrix);
    free(values);
    Get_dOrbitals_free(work);
  }
  free(offset);
  free(potential);
  free(gradient);
}
