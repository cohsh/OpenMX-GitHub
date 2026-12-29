/* Shared residual operations for reciprocal-space mixing. */
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "openmx_common.h"
#include "openmx_profile.h"
#include "mixing_grid.h"
#include <string.h>
#include "mixing_weight.h"
#include "tran_prototypes.h"
#include "tran_variables.h"

int Mixing_Grid_Channels(void)
{
  return SpinP_switch==3 ? 3 : SpinP_switch+1;
}

Grid_History Density_History(double ***re, double ***im, double **res_re, double **res_im)
{
  Grid_History grid = {re, im, res_re, res_im,
                       Solver==4 && TRAN_Poisson_flag!=2 ? GRID_TRANSPORT : GRID_DENSITY};
  return grid;
}

static double *grid_buffer(size_t count)
{
  double *values = malloc((count ? count : 1)*sizeof(*values));
  if (!values){
    fprintf(stderr, "Cannot allocate the reciprocal-space mixing buffer.\n");
    MPI_Abort(mpi_comm_level1, EXIT_FAILURE);
    exit(EXIT_FAILURE);
  }
  return values;
}

/* Histories of the fields consist of separately allocated grids. Keep the
   current grid at index zero and recycle the oldest grid for index one.
   The residuals must stay contiguous for the BLAS products. */
static void advance_component(double ***values, double **residual)
{
  const int last = List_YOUSO[38]-1;
  const size_t count = My_NumGridB_CB;
  if (!count) return;
  double **oldest = values[last];
  for (int m=last; m>1; m--) values[m] = values[m-1];
  values[1] = oldest;
  /* Each worker shifts a disjoint interval of grid points. Move from
     older to newer columns to avoid overwriting the next source.
     Column one is written by grid_residual before the next solve. */
  const int spins = Mixing_Grid_Channels();
  const int history = Mixing_switch==3 ? 1 : Num_Mixing_pDM;
  const size_t chunk = 2048;
#pragma omp parallel for collapse(2) schedule(static)
  for (int s=0; s<spins; s++){
    for (size_t k=0; k<count; k+=chunk){
      size_t bytes = (count-k<chunk ? count-k : chunk)*sizeof(double);
      memcpy(values[1][s]+k, values[0][s]+k, bytes);
      for (int m=history; m>1; m--){
        double *dst = residual[s]+(size_t)m*count+k;
        memcpy(dst, dst-count, bytes);
      }
    }
  }
}

static void advance_grid(Grid_History grid)
{
  double start = OpenMX_StartTimer(0);
  advance_component(grid.re, grid.res_re);
  advance_component(grid.im, grid.res_im);
  OpenMX_StopTimer(PROFILE_MIX_ADVANCE, start, 0);
}

/* Kerker uses the local norm. DIIS obtains it from the Gram matrix. */
static double grid_residual(Grid_History grid, const double *weights, int slot, int sum_norm)
{
  double start = OpenMX_StartTimer(0);
  const size_t offset = (size_t)slot*My_NumGridB_CB;
  double sum = 0.0;
  for (int s=0; s<Mixing_Grid_Channels(); s++){
    for (int k=0; k<My_NumGridB_CB; k++){
      double r = (grid.re[0][s][k]-grid.re[1][s][k])*weights[k];
      double i = (grid.im[0][s][k]-grid.im[1][s][k])*weights[k];
      grid.res_re[s][offset+k] = r;
      grid.res_im[s][offset+k] = i;
      if (sum_norm) sum += r*r + i*i;
      if (slot==2){
        grid.re[2][s][k] = grid.re[1][s][k];
        grid.im[2][s][k] = grid.im[1][s][k];
      }
    }
  }
  OpenMX_StopTimer(PROFILE_MIX_RESIDUAL, start, 0);
  return sum;
}

static void store_grid_norm(enum Grid_Field field, int pulay, double norm)
{
  if (field==GRID_POTENTIAL)
    norm /= 1.0e5*Ngrid1*Ngrid2*Ngrid3*Mixing_Grid_Channels();
  else if (field==GRID_DENSITY){
    if (pulay) norm = norm/Ngrid1/Ngrid2/Ngrid3/Mixing_Grid_Channels();
    else norm /= (double)Ngrid1*Ngrid2*Ngrid3;
  }
  Store_Mixing_History(norm);
}

static void set_grid_point(Grid_History grid, int s, int k, double r, double i, double limit)
{
  if (limit>0.0){
    double dr = r-grid.re[1][s][k], di = i-grid.im[1][s][k];
    if (limit<fabs(dr)+fabs(di)){
      r = sgn(dr)*limit + grid.re[1][s][k];
      i = sgn(di)*limit + grid.im[1][s][k];
    }
  }
  grid.re[0][s][k] = r;
  grid.im[0][s][k] = i;
}

static const double potential_limit = 300000.0;

/* Between Pulay steps, use the squared Kerker weight and no step limit. */
static void linear_grid(Grid_History grid, const double *weights, double mix, int between)
{
  double start = OpenMX_StartTimer(0);
  const double limit = between ? 0.0 : (grid.field==GRID_POTENTIAL ? potential_limit : 1000000.0);
  for (int s=0; s<Mixing_Grid_Channels(); s++){
    for (int k=0; k<My_NumGridB_CB; k++){
      double w = mix;
      if (weights) w *= 1.0/(between ? weights[k]*weights[k] : weights[k]);
      double r = w*grid.re[0][s][k] + (1.0-w)*grid.re[1][s][k];
      double i = w*grid.im[0][s][k] + (1.0-w)*grid.im[1][s][k];
      set_grid_point(grid, s, k, r, i, limit);
    }
  }
  OpenMX_StopTimer(PROFILE_MIX_UPDATE, start, 0);
}

static void Grid_Kerker(Grid_History grid, const double *weights, int change, double mix)
{
  double limit = Mixing_Weight_Limit();
  if (grid.field!=GRID_TRANSPORT) MPI_Barrier(mpi_comm_level1);
  double local = grid_residual(grid, weights, 1, 1), norm;
  MPI_Allreduce(&local, &norm, 1, MPI_DOUBLE, MPI_SUM, mpi_comm_level1);
  store_grid_norm(grid.field, 0, norm);

  if (change==1)
    mix = Update_Mixing_Weight(limit, grid.field==GRID_POTENTIAL ? MIX_POTENTIAL : MIX_RESIDUAL);
  else if (change==0 && grid.field!=GRID_TRANSPORT){
    weights = NULL;
    mix = grid.field==GRID_POTENTIAL ? 1.0 : 0.0;
  }
  linear_grid(grid, weights, mix, 0);
  advance_grid(grid);
}

static double residual_factor(double norm)
{
  if (norm>=1.0e-2) return 0.5;
  if (norm>=1.0e-4) return 0.6;
  if (norm>=1.0e-6) return 0.7;
  if (norm>=1.0e-8) return 0.8;
  if (norm>=1.0e-10) return 0.9;
  return 1.0;
}

/* Each grid point owns its two sums. Use ascending history order for both
   and apply the residual correction only after completing both sums. */
static void combine_grid(Grid_History grid, const double *weights, int m, const double *coeff)
{
  double start = OpenMX_StartTimer(0);
  const int spins = Mixing_Grid_Channels();
  const int squared = grid.field==GRID_TRANSPORT || NormRD[0]>1.0;
  const double factor = residual_factor(NormRD[0]);
  const double limit = grid.field==GRID_POTENTIAL ? potential_limit : 10000000.0;
  Mixing_weight = 0.1*Max_Mixing_weight;
  if (Mixing_weight<Min_Mixing_weight) Mixing_weight = Min_Mixing_weight;

#pragma omp parallel for collapse(2) schedule(static)
  for (int s=0; s<spins; s++){
    for (int k=0; k<My_NumGridB_CB; k++){
      double r = 0.0, i = 0.0, dr = 0.0, di = 0.0;
      for (int h=1; h<=m; h++){
        size_t p = (size_t)h*My_NumGridB_CB+k;
        dr += coeff[h-1]*grid.res_re[s][p];
        di += coeff[h-1]*grid.res_im[s][p];
        r += coeff[h-1]*grid.re[h][s][k];
        i += coeff[h-1]*grid.im[h][s][k];
      }
      double w = 1.0/(squared ? weights[k]*weights[k] : weights[k]);
      set_grid_point(grid, s, k, r+factor*dr*w, i+factor*di*w, limit);
    }
  }
  OpenMX_StopTimer(PROFILE_MIX_UPDATE, start, 0);
}

static void Grid_DIIS(Grid_History grid, const double *weights, int iteration)
{
  int m;
  if (iteration==1 || iteration==2){
    if (iteration==2) grid_residual(grid, weights, 2, 0);
    return;
  }

  grid_residual(grid, weights, 1, 0);
  double start = OpenMX_StartTimer(0);
  double *coeff = grid_buffer(Num_Mixing_pDM);
  double norm = Grid_Pulay(iteration, &m, grid.res_re, grid.res_im, coeff);
  store_grid_norm(grid.field, 1, norm);
  OpenMX_StopTimer(PROFILE_MIX_PULAY, start, 0);

  if (iteration%EveryPulay_SCF==0) combine_grid(grid, weights, m, coeff);
  else linear_grid(grid, weights, Update_Mixing_Weight(Max_Mixing_weight, MIX_RESIDUAL), 1);
  free(coeff);
  advance_grid(grid);
}

/* The 3D inverse uses full-size field storage and restores its CB input. */
void Grid_Inverse3D(Grid_History grid, double **output, double scale)
{
  double start = OpenMX_StartTimer(0);
  for (int s=0; s<Mixing_Grid_Channels(); s++){
    int last = s==2 ? 3 : s;
    Get_Value_inReal(s==2, output[s], output[last], grid.re[0][s], grid.im[0][s]);
    for (int b=0; b<My_NumGridB_AB; b++){
      output[s][b] *= scale;
      if (s==2) output[last][b] *= scale;
    }
  }
  OpenMX_StopTimer(PROFILE_MIX_INVERSE, start, 0);
}

void Grid_Density_Output(Grid_History grid, double *re, double *im,
                         const double *atom_re, const double *atom_im, double scale)
{
  if (grid.field==GRID_TRANSPORT){
    double start = OpenMX_StartTimer(0);
    /* Noncollinear NEGF transformation by Y. Xiao. Unlike the 3D inverse,
       this transform overwrites its input, so use the Poisson buffers. */
    for (int s=0; s<Mixing_Grid_Channels(); s++){
      for (int k=0; k<My_NumGridB_CB; k++){
        re[k] = grid.re[0][s][k];
        im[k] = grid.im[0][s][k];
      }
      Get_Value_inReal2D(s==2, Density_Grid_B[s], s==2 ? Density_Grid_B[3] : NULL, re, im);
    }
    OpenMX_StopTimer(PROFILE_MIX_INVERSE, start, 0);
  }
  else Grid_Inverse3D(grid, Density_Grid_B, scale);

  double start = OpenMX_StartTimer(0);
  Density_Grid_Copy_B2D(Density_Grid_B);
  if (grid.field!=GRID_TRANSPORT){
    for (int k=0; k<My_NumGridB_CB; k++){
      re[k] = Grid_Total_Density(grid.re[0], k)-atom_re[k];
      im[k] = Grid_Total_Density(grid.im[0], k)-atom_im[k];
    }
  }
  OpenMX_StopTimer(PROFILE_MIX_OUTPUT, start, 0);
}

static void timed_kerker_weights(Grid_History grid, double *weights, int pulay, int enabled)
{
  double start = OpenMX_StartTimer(0);
  Grid_Kerker_Weights(grid, weights, pulay, enabled);
  OpenMX_StopTimer(PROFILE_MIX_WEIGHTS, start, 0);
}

/* Select the initial Kerker step or the shared DIIS update for both
   charge density and potential. Return the inverse FFT normalization. */
double Mix_Grid(Grid_History grid, int iteration, int change, double mix)
{
  static int firsttime = 1;
  const int pulay = iteration>0;
  double *weights = grid_buffer(My_NumGridB_CB);
  if (firsttime) PrintMemory("Mix_Grid: weights", sizeof(*weights)*My_NumGridB_CB, NULL);
  firsttime = 0;

  if (pulay){
    timed_kerker_weights(grid, weights, 1, 1);
    Grid_DIIS(grid, weights, iteration);
  }
  if (iteration<=2){
    Clear_Grid_Pulay();
    if (pulay){
      change = 0;
      mix = iteration==1 ? 1.0 : Mixing_weight;
    }
    timed_kerker_weights(grid, weights, 0, change);
    Grid_Kerker(grid, weights, change, mix);
  }
  free(weights);
  return pulay ? 1.0/Ngrid1/Ngrid2/Ngrid3 : 1.0/((double)Ngrid1*Ngrid2*Ngrid3);
}

int Grid_Pulay_Step(int iteration)
{
  return iteration>6 ? iteration-(Pulay_SCF-3) : iteration;
}
