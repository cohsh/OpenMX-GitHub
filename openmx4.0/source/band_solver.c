/* Distributed complex eigensystems for band calculations. */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "openmx_common.h"
#include "band_solver.h"
#include "lapack_prototypes.h"

void F77_NAME(solve_evp_complex,SOLVE_EVP_COMPLEX)(
  int *, int *, dcomplex *, int *, double *, dcomplex *, int *, int *, int *, int *);
#ifndef kcomp
void F77_NAME(elpa_solve_evp_complex_2stage_double_impl,ELPA_SOLVE_EVP_COMPLEX_2STAGE_DOUBLE_IMPL)(
  int *, int *, dcomplex *, int *, double *, dcomplex *, int *, int *, int *, int *, int *, int *);
#endif

BandGrid band_grid_open(MPI_Comm comm, int row, int col, int local_rows,
                        int local_cols, int block, enum BandSpin mode)
{
  BandGrid grid = {0};
  int size;
  MPI_Comm_size(comm, &size);
  /* Keep the one-stage solver on small noncollinear process grids. */
  int one_stage = scf_eigen_lib_flag==1 || (mode==BAND_NONCOLLINEAR && size<5);
  if (!one_stage && scf_eigen_lib_flag!=2){
    fprintf(stderr, "The distributed band solver requires ELPA1 or ELPA2.\n");
    MPI_Abort(comm, EXIT_FAILURE);
    exit(EXIT_FAILURE);
  }
  grid.two_stage = !one_stage;
  grid.local_rows = local_rows;
  grid.local_cols = local_cols;
  grid.block = block;
  MPI_Comm_split(comm, col, row, &grid.rows);
  MPI_Comm_split(comm, row, col, &grid.cols);
  grid.row_comm = MPI_Comm_c2f(grid.rows);
  grid.col_comm = MPI_Comm_c2f(grid.cols);
  grid.world = MPI_Comm_c2f(comm);
  return grid;
}

void band_solve_complex(BandGrid *grid, int n, int states, dcomplex *matrix,
                        double *eigenvalues, dcomplex *vectors)
{
  double start = level_stdout>=2 ? MPI_Wtime() : 0.0;
  int ld = grid->local_rows;
#ifndef kcomp
  if (grid->two_stage){
    F77_NAME(elpa_solve_evp_complex_2stage_double_impl,ELPA_SOLVE_EVP_COMPLEX_2STAGE_DOUBLE_IMPL)(
      &n, &states, matrix, &ld, eigenvalues, vectors, &ld, &grid->block,
      &grid->local_cols, &grid->row_comm, &grid->col_comm, &grid->world);
  }
  else
#endif
  {
    F77_NAME(solve_evp_complex,SOLVE_EVP_COMPLEX)(
      &n, &states, matrix, &ld, eigenvalues, vectors, &ld, &grid->block,
      &grid->row_comm, &grid->col_comm);
  }
  grid->solves++;
  if (level_stdout>=2) grid->seconds += MPI_Wtime()-start;
}

void band_grid_close(BandGrid *grid)
{
  if (level_stdout>=2){
    int rank;
    MPI_Comm_rank(mpi_comm_level1, &rank);
    printf("<Band_DFT> rank=%d solves=%d solver_seconds=%.9g\n",
           rank, grid->solves, grid->seconds);
  }
  MPI_Comm_free(&grid->cols);
  MPI_Comm_free(&grid->rows);
}


void band_release(BandCache *cache)
{
  free(cache->vectors);
  free(cache->overlap);
  *cache = (BandCache){0};
}

/* Charge the budget only for successful allocations. Check the dimensions
   before multiplying them, including on platforms with 32-bit size_t. */
static dcomplex *reserve_blocks(size_t *available, size_t points, size_t spins,
                                 size_t rows, size_t cols, size_t *stride)
{
  if (!points || !spins || !rows || !cols ||
      *available/sizeof(dcomplex)/points/spins/rows < cols) return NULL;
  size_t bytes = points*spins*rows*cols*sizeof(dcomplex);
  dcomplex *data = malloc(bytes);
  if (data){
    *stride = rows*cols;
    *available -= bytes;
  }
  return data;
}

void band_prepare(BandCache *cache, int iteration, int basis, int order,
                  int states, int spins, int points, MPI_Comm comm)
{
  if (!cache) return;
  int reuse = iteration>1 && cache->iteration==iteration-1 &&
      cache->basis==basis && cache->order==order && cache->states==states &&
      cache->spins==spins && cache->points==points;
  MPI_Allreduce(MPI_IN_PLACE, &reuse, 1, MPI_INT, MPI_MIN, comm);
  if (reuse){
    cache->iteration = iteration;
    cache->reuse_overlap = cache->overlap!=NULL;
    return;
  }

  band_release(cache);
  const size_t mib = 1024u*1024u;
  size_t bytes = (size_t)Band_Cache_MiB<=SIZE_MAX/mib ? (size_t)Band_Cache_MiB*mib : 0;
  size_t available = bytes;
  if (basis>0 && states>0 && states<=order && points>0 && spins>0){
    cache->vectors = reserve_blocks(&available, points, spins, order, states,
                                    &cache->vector_size);
    if (cache->vectors)
      cache->overlap = reserve_blocks(&available, points, 1, basis, basis,
                                      &cache->overlap_size);
  }
  /* Fallback can require collective matrix construction. Agree on one
     path even if k points are unevenly distributed or allocation fails. */
  int mode = cache->overlap ? 2 : (cache->vectors ? 1 : 0);
  MPI_Allreduce(MPI_IN_PLACE, &mode, 1, MPI_INT, MPI_MIN, comm);
  if (mode==0) band_release(cache);
  else if (mode==1){
    free(cache->overlap);
    cache->overlap = NULL;
    cache->overlap_size = 0;
  }
  cache->basis = basis;
  cache->order = order;
  cache->states = states;
  cache->points = points;
  cache->spins = spins;
  cache->iteration = iteration;
  if (level_stdout>=2 || memoryusage_fileout){
    size_t used = sizeof(dcomplex)*points*(spins*cache->vector_size + cache->overlap_size);
    if (level_stdout>=2){
      int rank;
      MPI_Comm_rank(comm, &rank);
      printf("<Band_DFT> rank=%d points=%d vectors=%d overlap=%d cache_bytes=%zu\n",
             rank, points, mode>0, mode>1, used);
    }
    if (memoryusage_fileout) PrintMemory("Band cache", used, NULL);
  }
}

int band_vectors_ready(const BandCache *cache)
{
  return cache && cache->vectors;
}

int band_has_overlap(const BandCache *cache)
{
  return cache && cache->reuse_overlap;
}

dcomplex *band_vectors(BandCache *cache, int spin, int point)
{
  if (!band_vectors_ready(cache)) return NULL;
  return cache->vectors + ((size_t)spin*cache->points + point)*cache->vector_size;
}

dcomplex *band_overlap(BandCache *cache, int point)
{
  if (!cache || !cache->overlap) return NULL;
  return cache->overlap + point*cache->overlap_size;
}

static void copy_columns(dcomplex *dest, size_t ld_dest, const dcomplex *src,
                         size_t ld_src, int columns, int rows)
{
  for (int j=0; j<columns; j++)
    memcpy(dest+j*ld_dest, src+j*ld_src, rows*sizeof(*dest));
}

void band_pack_vectors(dcomplex *packed, const dcomplex *src, int n, int states)
{
  copy_columns(packed, states, src, n, n, states);
}

void band_unpack_vectors(dcomplex *dest, const dcomplex *packed, int n, int states)
{
  copy_columns(dest, n, packed, states, n, states);
}

/* Normalize overlap columns in their block-cyclic distribution. The
   collinear path historically corrects only negative eigenvalues. */
void band_overlap_basis(int n, dcomplex *vectors, double *values,
                        double *spectrum, enum BandSpin mode)
{
  for (int i=1; i<=n; i++){
    if (level_stdout>=3) printf("  Eigenvalues of OLP  %2d  %.12e\n", i, values[i]);
    double floor = mode==BAND_NONCOLLINEAR ? 1.0e-10 : 0.0;
    if (values[i]<floor || values[i]==0.0) values[i] = 1.0e-10;
    if (spectrum) spectrum[i] = values[i];
    values[i] = 1.0/sqrt(values[i]);
  }
  for (int j=0; j<na_cols; j++){
    int global = (np_cols*(j/nblk)+my_pcol)*nblk + j%nblk + 1;
    for (int i=0; i<na_rows; i++){
      size_t idx = (size_t)j*na_rows+i;
      vectors[idx].r *= values[global];
      vectors[idx].i *= values[global];
    }
  }
}

static void band_product(char trans_a, char trans_b, int rows, int n,
                         dcomplex *a, int *da, dcomplex *b, int *db,
                         dcomplex *result, int *dc)
{
  dcomplex alpha = {1.0, 0.0}, beta = {0.0, 0.0};
  int one = 1;
  F77_NAME(pzgemm,PZGEMM)(&trans_a, &trans_b, &rows, &n, &n, &alpha,
                            a, &one, &one, da, b, &one, &one, db,
                            &beta, result, &one, &one, dc);
}

/* X is the orthonormalizing transform. Compute X^H H X in place.
   Both products overwrite the entire result because beta is zero. */
void band_transform_block(int n, dcomplex *x, dcomplex *h, dcomplex *work)
{
  band_product('N', 'N', n, n, h, descH, x, descS, work, descC);
  band_product('C', 'N', n, n, x, descS, work, descC, h, descH);
}

/* Only the requested eigenvectors have been computed. */
void band_back_transform(int n, int states, dcomplex *vectors, dcomplex *x,
                         dcomplex *result, int *cv, int *sx, int *rh)
{
  band_product('T', 'T', states, n, vectors, cv, x, sx, result, rh);
}
