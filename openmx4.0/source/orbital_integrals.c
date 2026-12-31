/* Integrals between the orbitals of neighboring atoms on the real space grid. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "openmx_common.h"
#include "lapack_prototypes.h"
#include "force_density.h"
#include "atom_grid.h"
#include "grid_orbitals.h"
#include "orbital_integrals.h"
#include "pair_blocks.h"

/* Weights of the orbitals of a local atom at a displacement from it. */
typedef void (*PointWeights)(int atom, const double delta[3], const void *parameters,
                             double *weight);

/* Rows of tabulated functions at the overlap points of a pair. */
struct function_table {
  const double *values;
  const int *points;
  int functions;
};

static void pack_functions(double *dest, const void *source, int first, int count)
{
  const struct function_table *table = source;
  for (int p=first; p<first+count; p++, dest+=table->functions)
    memcpy(dest, table->values+(size_t)table->points[p]*table->functions,
           sizeof(*dest)*table->functions);
}

void integrate_neighbor(int rank, int atom, int h, int functions,
                        const double *table, double *result)
{
  const int orbitals = Spe_Total_CNO[WhatSpecies[natn[M2G[atom]][h]]];
  double *work = grid_workspace(functions+orbitals);
  integrate_rows(result, functions, pack_functions,
                 &(struct function_table){table, GListTAtoms1[atom][h], functions},
                 grid_neighbor(rank, atom, h, 0, orbitals), NumOLG[atom][h], work);
  free(work);
}

static void weighted_orbitals(int atom, int parts, PointWeights weights,
                              const void *parameters, double *table)
{
  const int global = M2G[atom], orbitals = Spe_Total_CNO[WhatSpecies[global]];
#pragma omp for
  for (int p=0; p<GridN_Atom[global]; p++){
    double delta[3], weight[3], *value = table+(size_t)p*parts*orbitals;
    atom_grid_displacement(atom, p, delta);
    weights(atom, delta, parameters, weight);
    for (int part=0; part<parts; part++)
      for (int i=0; i<orbitals; i++) *value++ = weight[part]*Orbs_Grid[atom][p][i];
  }
}

/* Without weights the parts are the derivatives of the orbitals of the local
   atom. The integral by parts gives the derivative of the neighbor a sign. */
static void integrate_blocks(int parts, PointWeights weights, const void *parameters,
                             double ****blocks[])
{
  const int most = List_YOUSO[7];
  int rank;
  MPI_Comm_rank(mpi_comm_level1, &rank);
  for (int part=0; part<parts; part++) blocks[part] = local_pair_blocks();
  double *table = Force_Buffer(Max_GridN_Atom, parts*most*sizeof(*table), 0);

#pragma omp parallel
  {
    double *products = Force_Buffer(parts*most, most*sizeof(*products), 0);
    for (int atom=1; atom<=Matomnum; atom++){
      const int global = M2G[atom], orbitals = Spe_Total_CNO[WhatSpecies[global]];
      if (weights) weighted_orbitals(atom, parts, weights, parameters, table);
      else grid_gradients(atom, table);
#pragma omp for schedule(dynamic)
      for (int h=0; h<=FNAN[global]; h++){
        const double *value = products;
        integrate_neighbor(rank, atom, h, parts*orbitals, table, products);
        for (int part=0; part<parts; part++)
          for (int i=0; i<orbitals; i++)
            for (int j=0; j<Spe_Total_CNO[WhatSpecies[natn[global][h]]]; j++, value++)
              blocks[part][atom][h][i][j] = weights ? *value : -*value;
      }
    }
    free(products);
  }
  free(table);
}

void gradient_integrals(double ****blocks[3])
{
  integrate_blocks(3, NULL, NULL, blocks);
}

static void position_weights(int atom, const double delta[3], const void *power, double *weight)
{
  for (int axis=0; axis<3; axis++){
    weight[axis] = 1.0;
    for (int n=0; n<*(const int*)power; n++) weight[axis] *= delta[axis];
  }
}

void position_integrals(int power, double ****blocks[3])
{
  integrate_blocks(3, position_weights, &power, blocks);
}

struct phase {
  const double *q;
  int from_atom;
};

static void phase_weights(int atom, const double delta[3], const void *parameters, double *weight)
{
  const struct phase *phase = parameters;
  const double *center = Gxyz[M2G[atom]]+1;
  double angle = 0.0;
  for (int k=0; k<3; k++)
    angle -= phase->q[k]*(phase->from_atom ? delta[k] : delta[k]+center[k]);
  weight[0] = cos(angle);
  weight[1] = sin(angle);
}

void phase_integrals(const double q[3], int from_atom, double ****blocks[2])
{
  integrate_blocks(2, phase_weights, &(struct phase){q, from_atom}, blocks);
}

/* Apply a matrix of atom pairs to one state and project the local rows. */
static void project_state(double ****matrix, const int *offset, int components, int width,
                          int states, const double *left, const double *right,
                          double *image, double *result)
{
  const int orbitals = offset[atomnum+1];
  const size_t length = (size_t)components*orbitals*width;
  memset(image, 0, sizeof(*image)*length);
  for (int atom=1; atom<=Matomnum; atom++){
    const int global = M2G[atom], rows = Spe_Total_CNO[WhatSpecies[global]];
    for (int h=0; h<=FNAN[global]; h++){
      const int neighbor = natn[global][h], cols = Spe_Total_CNO[WhatSpecies[neighbor]];
      for (int c=0; c<components; c++){
        const double *value = right+((size_t)c*orbitals+offset[neighbor])*width;
        double *row = image+((size_t)c*orbitals+offset[global])*width;
        for (int i=0; i<rows; i++)
          for (int j=0; j<cols; j++)
            for (int k=0; k<width; k++) row[i*width+k] += matrix[atom][h][i][j]*value[j*width+k];
      }
    }
  }
  for (int a=0; a<states; a++, left+=length, result+=width){
    double real = 0.0, imaginary = 0.0;
    for (size_t p=0; p<length; p++) real += left[p]*image[p];
    result[0] = real;
    if (width==1) continue;
    for (size_t p=0; p<length; p+=2) imaginary += left[p]*image[p+1]-left[p+1]*image[p];
    result[1] = imaginary;
  }
}

void state_integrals(int components, int complex_values, int states,
                     const double *left, const double *right, double *results[4])
{
  const int width = complex_values ? 2 : 1;
  double ****matrix[4] = {OLP[0]};
  int *offset = orbital_offsets();
  const size_t length = (size_t)components*offset[atomnum+1]*width;
  gradient_integrals(matrix+1);
  for (int m=0; m<4; m++){
#pragma omp parallel
    {
      double *image = Force_Buffer(length, sizeof(*image), 0);
#pragma omp for
      for (int b=0; b<states; b++)
        project_state(matrix[m], offset, components, width, states, left, right+b*length,
                      image, results[m]+(size_t)b*states*width);
      free(image);
    }
    MPI_Allreduce(MPI_IN_PLACE, results[m], states*states*width, MPI_DOUBLE, MPI_SUM, mpi_comm_level1);
    if (m) free(matrix[m]);
  }
  free(offset);
}
