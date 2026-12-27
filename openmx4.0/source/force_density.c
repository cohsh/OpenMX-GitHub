/* First-neighbor matrices for atomic forces and the stress tensor. */
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "openmx_common.h"
#include "force_density.h"

static void matrix_failure(const char *message)
{
  fprintf(stderr, "Force matrix: %s\n", message);
  MPI_Abort(mpi_comm_level1, EXIT_FAILURE);
  exit(EXIT_FAILURE);
}

static void *storage(size_t count, size_t size)
{
  void *p = calloc(count, size);
  if (!p) matrix_failure("allocation failed");
  return p;
}

/* Traverse the same component, atom, neighbor and orbital order when
   counting, packing and unpacking. The receive map is F_TopMAN even for
   overlap arrays that also have room for second-neighbor atoms. */
static int transfer(double *****matrix, int channels, const int *orbitals,
                    int peer, int sending, double *buffer)
{
  int atoms = sending ? F_Snd_Num[peer] : F_Rcv_Num[peer];
  if (!atoms) return 0;
  int count = 0;
  for (int s=0; s<channels; s++){
    for (int n=0; n<atoms; n++){
      int a = sending ? Snd_MAN[peer][n] : F_TopMAN[peer]+n;
      int g = sending ? Snd_GAN[peer][n] : Rcv_GAN[peer][n];
      int rows = orbitals[WhatSpecies[g]];
      for (int h=0; h<=FNAN[g]; h++){
        int cols = orbitals[WhatSpecies[natn[g][h]]];
        if (rows<=0 || cols<=0 || rows>(INT_MAX-count)/cols)
          matrix_failure("invalid MPI block size");
        if (buffer){
          for (int i=0; i<rows; i++){
            double *row = matrix[s][a][h][i];
            double *data = buffer+count+i*cols;
            if (sending) memcpy(data, row, sizeof(double)*cols);
            else memcpy(row, data, sizeof(double)*cols);
          }
        }
        count += rows*cols;
      }
    }
  }
  return count;
}

static void Exchange_Force_Matrix(double *****matrix, int channels, const int *orbitals)
{
  int rank, size;
  MPI_Comm_rank(mpi_comm_level1, &rank);
  MPI_Comm_size(mpi_comm_level1, &size);
  for (int step=1; step<size; step++){
    int to = (rank+step)%size;
    int from = (rank-step+size)%size;
    if (!F_Snd_Num[to] && !F_Rcv_Num[from]) continue;
    int send = transfer(matrix, channels, orbitals, to, 1, NULL);
    int recv = transfer(matrix, channels, orbitals, from, 0, NULL);
    double *buf = storage((size_t)send+recv, sizeof(double));
    if (send) transfer(matrix, channels, orbitals, to, 1, buf);
    MPI_Status status;
    MPI_Sendrecv(buf, send, MPI_DOUBLE, send ? to : MPI_PROC_NULL, 999,
                 buf+send, recv, MPI_DOUBLE, recv ? from : MPI_PROC_NULL, 999,
                 mpi_comm_level1, &status);
    if (recv){
      int actual;
      MPI_Get_count(&status, MPI_DOUBLE, &actual);
      if (actual!=recv) matrix_failure("unexpected receive length");
      transfer(matrix, channels, orbitals, from, 0, buf+send);
    }
    free(buf);
  }
}

static double *****with_neighbors(double *****local, int channels, const char *label)
{
  double *****matrix = storage(channels, sizeof(*matrix));
  size_t elements = 0;
  for (int s=0; s<channels; s++){
    matrix[s] = storage((size_t)Matomnum+MatomnumF+1, sizeof(*matrix[s]));
    for (int a=1; a<=Matomnum; a++) matrix[s][a] = local[s][a];
    for (int a=Matomnum+1; a<=Matomnum+MatomnumF; a++){
      int g = F_M2G[a];
      int rows = Spe_Total_CNO[WhatSpecies[g]];
      matrix[s][a] = storage((size_t)FNAN[g]+1, sizeof(*matrix[s][a]));
      for (int h=0; h<=FNAN[g]; h++){
        int cols = Spe_Total_CNO[WhatSpecies[natn[g][h]]];
        if (rows<=0 || cols<=0 || rows>INT_MAX/cols) matrix_failure("invalid orbital dimensions");
        double **block = storage(rows, sizeof(*block));
        block[0] = storage((size_t)rows*cols, sizeof(double));
        for (int i=1; i<rows; i++) block[i] = block[0]+i*cols;
        matrix[s][a][h] = block;
        elements += (size_t)rows*cols;
      }
    }
  }
  if (label) PrintMemory((char *)label, elements*sizeof(double), NULL);
  Exchange_Force_Matrix(matrix, channels, Spe_Total_CNO);
  return matrix;
}

ForceDensity Prepare_Force_Density(double *****local, int constraint, int report)
{
  ForceDensity result = {0};
  result.real = with_neighbors(local, SpinP_switch+1, report ? "Force: CDM0" : NULL);
  if (SO_switch || (Hub_U_switch && F_U_flag && SpinP_switch==3) || constraint
      || Zeeman_NCS_switch || Zeeman_NCO_switch)
    result.imag = with_neighbors(iDM[0], 2, report ? "Force: iDM0" : NULL);
  return result;
}

static void release(double *****matrix, int channels)
{
  if (!matrix) return;
  for (int s=0; s<channels; s++){
    for (int a=Matomnum+1; a<=Matomnum+MatomnumF; a++){
      for (int h=0; h<=FNAN[F_M2G[a]]; h++){
        free(matrix[s][a][h][0]);
        free(matrix[s][a][h]);
      }
      free(matrix[s][a]);
    }
    free(matrix[s]);
  }
  free(matrix);
}

void Free_Force_Density(ForceDensity density)
{
  release(density.real, SpinP_switch+1);
  release(density.imag, 2);
}

void Prepare_Force_Overlap(double *****kinetic, double *****overlap)
{
  if (Cnt_switch==1){
    for (int k=0; k<4; k++) Cont_Matrix0(kinetic[k], CntH0[k]);
    for (int k=0; k<4; k++) Cont_Matrix0(overlap[k], CntOLP[k]);
  }
  /* The full Hubbard potential acts on primitive orbitals. */
  if (Hub_U_switch==1 && Hub_U_occupation==1)
    Exchange_Force_Matrix(overlap, 4, Spe_Total_NO);
}
