/* Independent checks of mesh multiplicities, cache lifetimes and the
   mapping from a distributed matrix to contiguous eigenstate columns. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "../source/openmx_common.h"
#include "../source/band_solver.h"

static int mesh_check(void)
{
  int cells[4][3], *rows[4][3], **map[4], weights[12];
  double xyz[3][12], *axes[] = {xyz[0], xyz[1], xyz[2]}, sum;
  for (int i=0; i<4; i++){
    map[i] = rows[i];
    for (int j=0; j<3; j++) rows[i][j] = &cells[i][j];
  }

  /* Four by three has two inversion-fixed points on a Gamma-centered
     mesh, and none on the half-step mesh. Spinors use every point. */
  for (int mode=1; mode<=3; mode++){
    way_of_kpoint = mode;
    for (int nc=0; nc<=1; nc++){
      if (mode==2 && !nc) continue;
      int expected = nc ? 12 : (mode==3 ? 7 : 6);
      int total = band_mesh(nc ? BAND_NONCOLLINEAR : BAND_COLLINEAR,
                            4, 3, 1, map, weights, axes, &sum);
      if (total!=expected || sum!=12.0) return 1;
      for (int i=0; i<total; i++){
        if ((nc && weights[i]!=1) || xyz[2][i]!=0.0) return 1;
      }
      double first = mode==3 ? 0.0 : -0.375;
      if (mode!=2) first += Shift_K_Point;
      if (fabs(xyz[0][0]-first)>1.0e-15) return 1;
    }
  }
  return 0;
}

static int cache_check(int rank)
{
  BandCache cache = {0};
  int failed = 0;
  Band_Cache_MiB = 1;
  for (int step=1; step<=2; step++){
    band_prepare(&cache, step, 5, 5, 3, 2, 2, MPI_COMM_WORLD);
    failed |= !band_vectors_ready(&cache) || !band_overlap(&cache, 0);
    failed |= band_has_overlap(&cache)!=(step==2);
  }
  if (!failed){
    dcomplex input[25], output[25] = {{0}};
    for (int i=0; i<25; i++) input[i] = (dcomplex){i+1, -i};
    for (int s=0; s<2; s++)
      for (int k=0; k<2; k++){
        dcomplex *p = band_vectors(&cache, s, k);
        band_pack_vectors(p, input, 5, 3);
        p[0].r = 2*s+k;
      }
    dcomplex *p = band_vectors(&cache, 0, 1);
    band_unpack_vectors(output, p, 5, 3);
    for (int i=0; i<25; i++){
      if (output[i].r!=(i%5<3 ? i+1 : 0) || output[i].i!=(i%5<3 ? -i : 0)) failed = 1;
    }
  }

  /* One MiB fits the vectors alone. One oversized rank must force
     recomputation on all ranks, including those with small matrices. */
  band_prepare(&cache, 3, 256, 256, 4, 1, 1, MPI_COMM_WORLD);
  failed |= !band_vectors_ready(&cache) || band_overlap(&cache, 0)!=NULL;
  int order = rank==0 ? 512 : 5;
  band_prepare(&cache, 4, order, order, order, 1, 1, MPI_COMM_WORLD);
  failed |= band_vectors_ready(&cache);
  band_release(&cache);
  return failed;
}

static int distribution_check(int rank, int ranks)
{
  /* A 1 by P grid with unit blocks assigns every P-th column to a rank. */
  enum { n = 7, states = 3 };
  dcomplex source[n*n], dest[n*states];
  int columns = 0;
  for (int j=rank; j<n; j+=ranks){
    for (int i=0; i<n; i++) source[n*columns+i] = (dcomplex){10*j+i, j-2*i};
    columns++;
  }
  int *lo = malloc(sizeof(*lo)*2*ranks);
  if (!lo) MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
  int *hi = lo+ranks;
  band_partition(states, ranks, lo, hi);
  BandGrid grid = band_grid_open(MPI_COMM_WORLD, 0, rank, n, columns, 1, BAND_COLLINEAR);
  band_collect_vectors(&grid, MPI_COMM_WORLD, n, states, lo, hi, source, dest, 0);
  int failed = 0, at = 0;
  for (int j=0; j<n; j++){
    for (int i=lo[rank]-1; i<hi[rank]; i++){
      dcomplex value = dest[at++];
      if (value.r!=10*j+i || value.i!=j-2*i) failed = 1;
    }
  }
  MPI_Allreduce(MPI_IN_PLACE, &at, 1, MPI_INT, MPI_SUM, MPI_COMM_WORLD);
  band_grid_close(&grid);
  free(lo);
  return failed || at!=n*states;
}

int main(int argc, char **argv)
{
  int rank, ranks;
  MPI_Init(&argc, &argv);
  mpi_comm_level1 = MPI_COMM_WORLD;
  MPI_Comm_rank(mpi_comm_level1, &rank);
  MPI_Comm_size(mpi_comm_level1, &ranks);
  scf_eigen_lib_flag = 1;
  int failed = mesh_check();
  failed |= cache_check(rank);
  failed |= distribution_check(rank, ranks);
  MPI_Allreduce(MPI_IN_PLACE, &failed, 1, MPI_INT, MPI_MAX, mpi_comm_level1);
  if (rank==0) printf("Band checks on %d ranks %s\n", ranks, failed ? "failed" : "passed");
  MPI_Finalize();
  return failed ? EXIT_FAILURE : EXIT_SUCCESS;
}
