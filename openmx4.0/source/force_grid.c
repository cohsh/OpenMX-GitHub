/* Grid contributions to atomic forces and the stress tensor. */
#include <stdio.h>
#include <stdlib.h>
#include <omp.h>
#include "openmx_common.h"
#include "force_density.h"
#include "grid_orbitals.h"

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

/* Force and stress term 3 use the same derivative of the density. */
typedef double GridGradient[3];

/* Include the spin multiplicity and the sign of the imaginary channel.
   Points outside the local potential grid have zero weight. */
static inline void derivative_potential(int point, double *v)
{
  if (point<0){
    for (int s=0; s<=SpinP_switch; s++) v[s] = 0.0;
    return;
  }
  int diagonal = SpinP_switch==0 ? 1 : 2;
  for (int s=0; s<diagonal; s++){
    double value = F_dVHart_flag*dVHart_Grid[point] + F_Vxc_flag*Vxc_Grid[s][point];
    if (ProExpn_VNA==0) value += F_VNA_flag*VNA_Grid[point];
    if (E_Field_switch==1) value += F_VEF_flag*VEF_Grid[point];
    v[s] = (SpinP_switch==0 ? 4.0 : 2.0)*value;
  }
  if (SpinP_switch==3){
    v[2] = 4.0*(F_Vxc_flag*Vxc_Grid[2][point]);
    v[3] = 4.0*(-F_Vxc_flag*Vxc_Grid[3][point]);
  }
}

/* Contract independent overlap points together. Only the central orbital
   is differentiated, so the neighbor uses the ordinary density kernel. */
OPENMX_INLINE int contract_gradient(int rank, int atom, int h, int first,
                                    int rows, const GridGradient *gradient,
                                    GridOrbitalBlock *right, GridGradient *result)
{
  const int neighbor = natn[M2G[atom]][h];
  const int cols = Spe_Total_CNO[WhatSpecies[neighbor]];
  const int count = grid_block_size(first, NumOLG[atom][h]);
  const int *center = GListTAtoms1[atom][h]+first;
  const GridGradient *g[DensityBlock];
  for (int lane=0; lane<count; lane++)
    g[lane] = gradient + (size_t)center[lane]*rows;
  load_orbitals(right, grid_neighbor(rank, atom, h, neighbor, 0), 0, cols, first, count);

  const int channels = SpinP_switch+1;
  for (int k=0; k<count*channels; k++)
    for (int axis=0; axis<3; axis++) result[k][axis] = 0.0;
  for (int s=0; s<channels; s++){
    double **matrix = DM[0][s][atom][h];
    for (int i=0; i<rows; i++){
      GridOrbitalBlock row;
      contract_grid_row(row, cols, right, matrix[i]);
      for (int lane=0; lane<count; lane++)
        for (int axis=0; axis<3; axis++)
          result[lane*channels+s][axis] += g[lane][i][axis]*row[lane];
    }
  }
  return count;
}

static inline void add_gradients(GridGradient sum, const GridGradient *terms,
                                 const double *potential, const int *center, int count)
{
  const size_t channels = SpinP_switch+1;
  for (int q=0; q<count; q++){
    const double *v = potential+channels*center[q];
    for (int s=0; s<=SpinP_switch; s++)
      for (int axis=0; axis<3; axis++) sum[axis] += terms[s][axis]*v[s];
    terms += channels;
  }
}

/* Batch adjacent neighbors in one reusable overlap buffer. Only the
   final additions depend on neighbor, overlap and spin order. */
OPENMX_AVX2
static void sum_force_gradients(int rank, int atom, int rows, const GridGradient *gradient,
                                const double *potential, GridOrbitalBlock *right,
                                GridGradient *terms, GridGradient sum)
{
  const int last = FNAN[M2G[atom]];
  const size_t channels = SpinP_switch+1;
  const int *count = NumOLG[atom];

  for (int first=0; first<=last; ){
    if (count[first]>Max_NumOLG){
      fprintf(stderr, "Inconsistent grid overlap count.\n");
      abort();
    }
    int end = first;
    size_t used = 0;
    while (end<=last && used+count[end]<=(size_t)Max_NumOLG){
      const int h = end++;
      GridGradient local[4*DensityBlock];
#pragma omp for schedule(static) nowait
      for (int q=0; q<count[h]; q+=DensityBlock){
        GridGradient *block = terms ? terms + channels*(used+q) : local;
        int n = contract_gradient(rank, atom, h, q, rows, gradient, right, block);
        if (!terms) add_gradients(sum, local, potential, GListTAtoms1[atom][h]+q, n);
      }
      used += count[h];
    }

    if (terms){
#pragma omp barrier
#pragma omp master
      {
        size_t offset = 0;
        for (int h=first; h<end; h++){
          add_gradients(sum, terms+offset, potential, GListTAtoms1[atom][h], count[h]);
          offset += channels*count[h];
        }
      }
#pragma omp barrier
    }
    first = end;
  }
}

/* Pass a rank-local stress tensor for the strain derivative.
   The force path updates the owning atoms directly. */
void Integrate_Grid_Gradient(int rank, double *stress, int report_times)
{
  if (!Matomnum || !Max_GridN_Atom || !Max_NumOLG) return;
  const size_t orbitals = List_YOUSO[7];
  const size_t channels = SpinP_switch+1;
  const size_t points = Max_GridN_Atom;
  GridGradient *gradient = Force_Buffer(points, orbitals*sizeof(*gradient), 0);
  double *potential = Force_Buffer(points, channels*sizeof(*potential), 0);
  GridGradient *offset = stress ? Force_Buffer(points, sizeof(*offset), 0) : NULL;
  GridGradient *terms = NULL;
  double t0=0, t1=0, t2=0, t3=0, t4=0, t5=0, t6=0, t7=0, t8=0;

#pragma omp parallel
  {
    struct WORK_DORBITAL work;
    Get_dOrbitals_init(&work);
    double *scratch = Force_Buffer(orbitals, 4*sizeof(double)+sizeof(GridOrbitalBlock), 0);
    double *dchi[4];
    for (int i=0; i<4; i++) dchi[i] = scratch+i*orbitals;
    GridOrbitalBlock *right = (GridOrbitalBlock *)(scratch+4*orbitals);
    double time1=0.0, time2=0.0, start, middle, finish;

#pragma omp master
    {
      if (!stress && omp_get_num_threads()>1)
        terms = Force_Buffer(Max_NumOLG, channels*sizeof(*terms), 0);
    }

    for (int atom=1; atom<=Matomnum; atom++){
      int global = M2G[atom], species = WhatSpecies[global];
      int rows = Spe_Total_CNO[species];
      /* Complete the previous atom before overwriting the shared grids. */
#pragma omp barrier
      if (report_times) dtime(&start);
#pragma omp for
      for (int p=0; p<GridN_Atom[global]; p++){
        double xyz[4];
        Get_Grid_XYZ(GridListAtom[atom][p], xyz);
        int cell = CellListAtom[atom][p];
        double dx = xyz[1]+atv[cell][1]-Gxyz[global][1];
        double dy = xyz[2]+atv[cell][2]-Gxyz[global][2];
        double dz = xyz[3]+atv[cell][3]-Gxyz[global][3];
        if (stress){
          offset[p][0] = dx;
          offset[p][1] = dy;
          offset[p][2] = dz;
        }
        if (Cnt_switch==0) Get_dOrbitals_work(species, dx, dy, dz, dchi, work);
        else Get_Cnt_dOrbitals(atom, dx, dy, dz, dchi);
        for (int i=0; i<rows; i++)
          for (int axis=0; axis<3; axis++)
            gradient[(size_t)p*rows+i][axis] = dchi[axis+1][i];
        derivative_potential(MGridListAtom[atom][p], potential+channels*p);
      }
      if (report_times){
        dtime(&middle);
        time1 += middle-start;
      }

      if (stress){
        /* Keep the reduction for each neighbor. The strain derivative
           contributes the negative outer product with the displacement. */
        for (int h=0; h<=FNAN[global]; h++){
          /* Keep the work distribution in points, including partial
             blocks at thread boundaries. */
          GridGradient block[4*DensityBlock];
          int first = -1;
#pragma omp for reduction(+:t0,t1,t2,t3,t4,t5,t6,t7,t8)
          for (int q=0; q<NumOLG[atom][h]; q++){
            if (q<first || first<0 || q-first>=DensityBlock){
              first = q;
              contract_gradient(rank, atom, h, first, rows, gradient, right, block);
            }
            const GridGradient *local = block + channels*(q-first);
            int p = GListTAtoms1[atom][h][q];
            for (int s=0; s<=SpinP_switch; s++){
              double v = potential[channels*p+s];
              t0 -= offset[p][0]*local[s][0]*v;
              t1 -= offset[p][1]*local[s][0]*v;
              t2 -= offset[p][2]*local[s][0]*v;
              t3 -= offset[p][0]*local[s][1]*v;
              t4 -= offset[p][1]*local[s][1]*v;
              t5 -= offset[p][2]*local[s][1]*v;
              t6 -= offset[p][0]*local[s][2]*v;
              t7 -= offset[p][1]*local[s][2]*v;
              t8 -= offset[p][2]*local[s][2]*v;
            }
          }
        }
#pragma omp master
        {
          const double tensor[] = {t0,t1,t2,t3,t4,t5,t6,t7,t8};
          for (int k=0; k<9; k++) stress[k] += tensor[k]*GridVol;
          t0 = t1 = t2 = t3 = t4 = t5 = t6 = t7 = t8 = 0.0;
        }
      }
      else {
        GridGradient force = {0};
        sum_force_gradients(rank, atom, rows, gradient, potential, right, terms, force);
#pragma omp master
        {
          for (int k=0; k<3; k++) Gxyz[global][17+k] += force[k]*GridVol;
          if (level_stdout>=2){
            printf("<Force>  force(3) myid=%d  Mc_AN=%d Gc_AN=%d", rank, atom, global);
            for (int k=0; k<3; k++) printf("  %.16e", force[k]*GridVol);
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
    free(scratch);
    Get_dOrbitals_free(work);
  }
  free(terms);
  free(offset);
  free(potential);
  free(gradient);
}
