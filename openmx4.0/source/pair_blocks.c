/* Matrix blocks between atoms and their neighbors. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "openmx_common.h"
#include "force_density.h"
#include "pair_blocks.h"

static int orbital_count(int global)
{
  return Spe_Total_CNO[WhatSpecies[global]];
}

/* Orbitals of all neighbors of an atom. */
static size_t row_length(int global)
{
  size_t length = 0;
  for (int h=0; h<=FNAN[global]; h++) length += orbital_count(natn[global][h]);
  return length;
}

/* The tables of pointers precede the values. */
static double ****allocate_blocks(int atoms, const int *list, size_t *count)
{
  size_t neighbors = 0, rows = 0;
  *count = 0;
  for (int atom=1; atom<=atoms; atom++){
    const int global = list ? list[atom] : atom, orbitals = orbital_count(global);
    neighbors += FNAN[global]+1;
    rows += (size_t)orbitals*(FNAN[global]+1);
    *count += orbitals*row_length(global);
  }

  double ****blocks = Force_Zeros((atoms+1+neighbors+rows)*sizeof(void*)
                                  +*count*sizeof(double), 1);
  double ***neighbor = (double***)(blocks+atoms+1);
  double **row = (double**)(neighbor+neighbors);
  double *value = (double*)(row+rows);
  for (int atom=1; atom<=atoms; atom++){
    const int global = list ? list[atom] : atom;
    blocks[atom] = neighbor;
    for (int h=0; h<=FNAN[global]; h++){
      *neighbor++ = row;
      for (int i=0; i<orbital_count(global); i++){
        *row++ = value;
        value += orbital_count(natn[global][h]);
      }
    }
  }
  return blocks;
}

double ****local_pair_blocks(void)
{
  size_t count;
  return allocate_blocks(Matomnum, M2G, &count);
}

double ****gather_pair_blocks(double ****local)
{
  const size_t most = 1<<27;
  size_t count;
  double ****all = allocate_blocks(atomnum, NULL, &count), *values = all[1][0][0];
  for (int atom=1; atom<=Matomnum; atom++){
    const int global = M2G[atom];
    for (int h=0; h<=FNAN[global]; h++)
      for (int i=0; i<orbital_count(global); i++)
        memcpy(all[global][h][i], local[atom][h][i],
               sizeof(double)*orbital_count(natn[global][h]));
  }
  for (size_t first=0; first<count; first+=most)
    MPI_Allreduce(MPI_IN_PLACE, values+first, count-first<most ? count-first : most,
                  MPI_DOUBLE, MPI_SUM, mpi_comm_level1);
  return all;
}

void write_pair_blocks(FILE *file, int parts, double ****blocks[])
{
  int rank;
  MPI_Comm_rank(mpi_comm_level1, &rank);
  for (int global=1; global<=atomnum; global++){
    const int owner = G2ID[global], atom = F_G2M[global];
    if (rank!=owner && rank!=Host_ID) continue;
    const size_t count = parts*orbital_count(global)*row_length(global);
    double *values = Force_Buffer(count, sizeof(*values), 0), *next = values;

    if (rank==owner)
      for (int h=0; h<=FNAN[global]; h++)
        for (int i=0; i<orbital_count(global); i++)
          for (int j=0; j<orbital_count(natn[global][h]); j++)
            for (int part=0; part<parts; part++) *next++ = blocks[part][atom][h][i][j];

    if (rank!=Host_ID)
      MPI_Send(values, count, MPI_DOUBLE, Host_ID, 0, mpi_comm_level1);
    else {
      if (rank!=owner)
        MPI_Recv(values, count, MPI_DOUBLE, owner, 0, mpi_comm_level1, MPI_STATUS_IGNORE);
      fwrite(values, sizeof(*values), count, file);
    }
    free(values);
  }
}

void collect_pair_blocks(int parts, double ****blocks[])
{
  for (int part=0; part<parts; part++){
    double ****local = blocks[part];
    blocks[part] = gather_pair_blocks(local);
    free(local);
  }
}

int *orbital_offsets(void)
{
  int *offset = Force_Buffer(atomnum+2, sizeof(*offset), 1);
  for (int atom=1; atom<=atomnum; atom++) offset[atom+1] = offset[atom]+orbital_count(atom);
  return offset;
}
