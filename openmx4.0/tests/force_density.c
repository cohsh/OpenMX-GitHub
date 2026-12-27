/* A ring of atoms with unequal orbital counts and separate spin channels. */
#include <stdio.h>
#include <stdlib.h>
#include "../source/openmx_common.h"
#include "../source/force_density.h"

typedef struct {
  double data[4][2][2][2];
  double *row[4][2][2];
  double **block[4][2];
  double ***local[4][2];
  double ****channel[4];
} Fixture;

static double element(int atom, int channel, int h, int i, int j)
{
  return 10000.0*atom + 1000*channel + 100*h + 10*i + j;
}

static void prepare(Fixture *f, int atom, int offset)
{
  for (int c=0; c<4; c++){
    f->channel[c] = f->local[c];
    f->local[c][1] = f->block[c];
    for (int h=0; h<2; h++){
      f->block[c][h] = f->row[c][h];
      for (int i=0; i<2; i++){
        f->row[c][h][i] = f->data[c][h][i];
        for (int j=0; j<2; j++) f->data[c][h][i][j] = element(atom, c+offset, h, i, j);
      }
    }
  }
}

static int verify(double *****view, Fixture *f, int channels, int offset)
{
  for (int c=0; c<channels; c++){
    if (view[c][1]!=f->local[c][1]) return 1;
    for (int a=1; a<=1+MatomnumF; a++){
      int atom = F_M2G[a];
      for (int h=0; h<2; h++){
        int other = natn[atom][h];
        for (int i=0; i<=WhatSpecies[atom]; i++)
          for (int j=0; j<=WhatSpecies[other]; j++)
            if (view[c][a][h][i][j]!=element(atom, c+offset, h, i, j)) return 1;
      }
    }
  }
  return 0;
}

/* Two active workers in a larger allocation. Keep the incoming tensor
   and the scalar prefactor when reducing all nine components. */
static int check_stress(void)
{
  StressPart *parts = Thread_Stress(5);
  double total[9];
  for (int i=0; i<9; i++){
    total[i] = -1.0;
    parts[0][i] = i;
    parts[1][i] = i+2;
  }
  Sum_Thread_Stress(parts, 5, 0.5, total);
  Sum_Thread_Stress(parts, 5, 1.0, total);
  free(parts);
  for (int i=0; i<9; i++) if (total[i]!=i) return 1;
  return 0;
}

int main(int argc, char **argv)
{
  int rank, ranks;
  MPI_Init(&argc, &argv);
  mpi_comm_level1 = MPI_COMM_WORLD;
  MPI_Comm_rank(mpi_comm_level1, &rank);
  MPI_Comm_size(mpi_comm_level1, &ranks);
  int previous = (rank+ranks-1)%ranks, next = (rank+1)%ranks;
  int counts[] = {1, 2}, map[] = {0, rank+1, previous+1}, local = 1;
  int species[ranks+1], last[ranks+1], pairs[ranks+1][2], *neighbors[ranks+1];
  int send[ranks], receive[ranks], first[ranks];
  int *local_ids[ranks], *global_ids[ranks], *received_ids[ranks];
  for (int r=0; r<ranks; r++){
    int a = r+1;
    neighbors[a] = pairs[a];
    pairs[a][0] = a;
    pairs[a][1] = (r+1)%ranks+1;
    last[a] = 1;
    species[a] = r%2;
    send[r] = ranks>1 && r==next;
    receive[r] = ranks>1 && r==previous;
    first[r] = 2;
    local_ids[r] = &local;
    global_ids[r] = &map[1];
    received_ids[r] = &map[2];
  }
  Matomnum = 1;
  MatomnumF = ranks>1;
  Spe_Total_CNO = counts;
  F_M2G = map;
  FNAN = last;
  natn = neighbors;
  WhatSpecies = species;
  F_Snd_Num = send;
  F_Rcv_Num = receive;
  F_TopMAN = first;
  Snd_MAN = local_ids;
  Snd_GAN = global_ids;
  Rcv_GAN = received_ids;

  Fixture real, imag;
  prepare(&real, rank+1, 0);
  prepare(&imag, rank+1, 4);
  double *****history[] = {imag.channel};
  iDM = history;
  int failed = check_stress();
  const int modes[] = {0, 1, 3};
  for (int i=0; i<3; i++){
    SpinP_switch = modes[i];
    SO_switch = modes[i]==3;
    ForceDensity view = Prepare_Force_Density(real.channel, 0, 0);
    failed |= verify(view.real, &real, modes[i]+1, 0);
    failed |= SO_switch ? verify(view.imag, &imag, 2, 4) : view.imag!=NULL;
    Free_Force_Density(view);
  }
  MPI_Allreduce(MPI_IN_PLACE, &failed, 1, MPI_INT, MPI_MAX, mpi_comm_level1);
  if (!rank && !failed) printf("Force density checks passed on %d ranks\n", ranks);
  MPI_Finalize();
  return failed ? EXIT_FAILURE : EXIT_SUCCESS;
}
