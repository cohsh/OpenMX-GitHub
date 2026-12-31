/* Distributed complex eigensystems for band calculations. */
#include <math.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "openmx_common.h"
#include <omp.h>
#include "band_solver.h"
#include "force_density.h"
#include "openmx_profile.h"
#include "lapack_prototypes.h"
#include "tran_variables.h"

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

void band_solve_complex(BandGrid *grid, enum BandMatrix kind, int n, int states,
                        dcomplex *matrix,
                        double *eigenvalues, dcomplex *vectors)
{
  double start = OpenMX_StartTimer(level_stdout>=2);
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
  grid->seconds += OpenMX_StopTimer(kind==BAND_OVERLAP ? PROFILE_OVERLAP : PROFILE_HAMILTONIAN,
                                   start, level_stdout>=2);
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

/* Vectors require all local points. Overlaps may occupy a prefix of them.
   Divide before multiplying, including on platforms with 32-bit size_t. */
static dcomplex *reserve_blocks(size_t *available, int points, size_t spins,
                                size_t rows, size_t cols, size_t *stride, int *prefix)
{
  if (points<=0 || !spins || !rows || !cols) return NULL;
  size_t elements = *available / sizeof(dcomplex);
  size_t capacity = elements / spins / rows / cols;
  if (capacity<(size_t)points){
    if (!prefix || !capacity) return NULL;
    points = (int)capacity;
  }
  size_t bytes = (size_t)points*spins*rows*cols*sizeof(dcomplex);
  dcomplex *data = malloc(bytes);
  if (data){
    *stride = rows*cols;
    if (prefix) *prefix = points;
    *available -= bytes;
  }
  return data;
}

void band_prepare(BandCache *cache, int iteration, int basis, int order,
                  int states, int spins, int first, int points, MPI_Comm comm)
{
  if (!cache) return;
  const int layout[] = {first, basis, order, states, Band_Cache_MiB};
  int reuse = iteration>1 && cache->iteration==iteration-1 &&
              cache->points==points && cache->spins==spins &&
              !memcmp(cache->layout, layout, sizeof(layout));
  MPI_Allreduce(MPI_IN_PLACE, &reuse, 1, MPI_INT, MPI_MIN, comm);
  if (reuse){
    cache->iteration = iteration;
    cache->reuse_overlap = 1;
    return;
  }

  band_release(cache);
  const size_t mib = 1024u*1024u;
  size_t bytes = (size_t)Band_Cache_MiB<=SIZE_MAX/mib ? (size_t)Band_Cache_MiB*mib : 0;
  size_t available = bytes;
  int eligible = basis>0 && states>0 && states<=order && points>0 && spins>0;
  if (eligible)
    cache->vectors = reserve_blocks(&available, points, spins, order, states,
                                    &cache->vector_size, NULL);
  /* Replay needs collective gathers. Release every provisional allocation
     before using the budget for overlaps if any rank must replay. */
  cache->vectors_ready = !points || cache->vectors!=NULL;
  MPI_Allreduce(MPI_IN_PLACE, &cache->vectors_ready, 1, MPI_INT, MPI_MIN, comm);
  if (!cache->vectors_ready){
    band_release(cache);
    available = bytes;
  }
  if (eligible)
    cache->overlap = reserve_blocks(&available, points, 1, basis, basis,
                                    &cache->overlap_size, &cache->overlap_points);
  cache->complete_overlap = cache->overlap_points==points;
  MPI_Allreduce(MPI_IN_PLACE, &cache->complete_overlap, 1, MPI_INT, MPI_MIN, comm);
  memcpy(cache->layout, layout, sizeof(layout));
  cache->points = points;
  cache->spins = spins;
  cache->iteration = iteration;
  size_t used = bytes-available;
  OpenMX_ProfileCache(used);
  if (level_stdout>=2 || memoryusage_fileout){
    if (level_stdout>=2){
      int rank;
      MPI_Comm_rank(comm, &rank);
      printf("<Band_DFT> rank=%d points=%d vectors=%d overlap=%d cache_bytes=%zu overlap_points=%d\n",
             rank, points, cache->vectors_ready, cache->overlap!=NULL, used, cache->overlap_points);
    }
    if (memoryusage_fileout) PrintMemory("Band cache", used, NULL);
  }
}

int band_vectors_ready(const BandCache *cache)
{
  return cache && cache->vectors_ready;
}

dcomplex *band_vectors(BandCache *cache, int spin, int point)
{
  if (!band_vectors_ready(cache) || spin<0 || spin>=cache->spins ||
      point<0 || point>=cache->points) return NULL;
  return cache->vectors + ((size_t)spin*cache->points + point)*cache->vector_size;
}

static int need_overlap(const BandCache *cache, int covered, int repeated)
{
  return !covered || (!repeated && !cache->reuse_overlap);
}

int band_gather_overlap(const BandCache *cache, int repeated)
{
  return need_overlap(cache, cache && cache->complete_overlap, repeated);
}

BandOverlap band_overlap(const BandCache *cache, int point, int repeated, dcomplex *scratch)
{
  int covered = cache && point>=0 && point<cache->overlap_points;
  dcomplex *transform = covered ? cache->overlap + point*cache->overlap_size : scratch;
  return (BandOverlap){transform, need_overlap(cache, covered, repeated)};
}

static void copy_columns(dcomplex *dest, size_t ld_dest, const dcomplex *src,
                         size_t ld_src, int columns, int rows)
{
  double start = OpenMX_StartTimer(0);
  for (int j=0; j<columns; j++)
    memcpy(dest+j*ld_dest, src+j*ld_src, rows*sizeof(*dest));
  OpenMX_StopTimer(PROFILE_PACK, start, 0);
}

void band_pack_vectors(dcomplex *packed, const dcomplex *src, int n, int states)
{
  copy_columns(packed, states, src, n, n, states);
}

void band_unpack_vectors(dcomplex *dest, const dcomplex *packed, int n, int states)
{
  copy_columns(dest, n, packed, states, n, states);
}

/* Convert a block-cyclic matrix to the contiguous local state interval
   consumed by the density routines. One process owns the full matrix and
   needs no index or communication buffers. */
static int band_global_index(int local, int block, int coordinate, int ranks)
{
  return ((local/block)*ranks + coordinate)*block + local%block + 1;
}

static void distribution_error(MPI_Comm comm)
{
  fprintf(stderr, "Cannot redistribute matrix entries. Check dimensions and workspace.\n");
  MPI_Abort(comm, EXIT_FAILURE);
  exit(EXIT_FAILURE);
}

static int *entry_counts(int size, MPI_Comm comm)
{
  if (size<1) distribution_error(comm);
  return Force_Zeros(size, 2*sizeof(int));
}

/* Each complex entry travels with a row and column index. The two
   buffers hold the outgoing entries and a single peer's reply. */
typedef struct {
  int *indices, *incoming;
  double *values, *received;
} BandEntries;

static BandEntries entry_buffers(size_t ns, size_t nr, MPI_Comm comm, int report)
{
  if (!ns && !nr) return (BandEntries){0};
  /* Keep disjoint buffer addresses on ranks that only send or receive. */
  if (!ns) ns = 1;
  if (!nr) nr = 1;
  if (ns>SIZE_MAX-nr || ns+nr>SIZE_MAX/2) distribution_error(comm);
  size_t length = 2*(ns+nr);
  int *indices = Force_Buffer(length, sizeof(*indices), 0);
  double *values = Force_Buffer(length, sizeof(*values), 0);
  if (report){
    PrintMemory("Band vector indices", length*sizeof(*indices), NULL);
    PrintMemory("Band vector entries", length*sizeof(*values), NULL);
  }
  return (BandEntries){indices, indices+2*ns, values, values+2*ns};
}

static inline void pack_entry(BandEntries *data, size_t pos, int row, int col, dcomplex z)
{
  size_t i = 2*pos;
  data->indices[i] = row;
  data->indices[i+1] = col;
  data->values[i] = z.r;
  data->values[i+1] = z.i;
}

/* Received coordinates may describe a one-based state interval or a
   zero-based local matrix. Check them before forming a column offset. */
static void unpack_entries(const BandEntries *data, int count, dcomplex *matrix,
                           int row0, int col0, int rows, int cols, MPI_Comm comm)
{
  for (int i=0; i<2*count; i+=2){
    int row = data->incoming[i], col = data->incoming[i+1];
    if (row<row0 || col<col0 || row-row0>=rows || col-col0>=cols)
      distribution_error(comm);
    size_t at = (size_t)(col-col0)*rows + (row-row0);
    matrix[at] = (dcomplex){data->received[i], data->received[i+1]};
  }
}

static int ring_peer(int rank, int step, int size)
{
  return (int)(((int64_t)rank+step+size)%size);
}

static void exchange_entries(int to, int from, int ns, int nr, const BandEntries *data,
                             size_t offset, MPI_Comm comm)
{
  if (!ns && !nr) return;
  if (!ns){
    to = MPI_PROC_NULL;
    offset = 0;
  }
  if (!nr) from = MPI_PROC_NULL;
  MPI_Sendrecv(data->indices+2*offset, 2*ns, MPI_INT, to, 999, data->incoming, 2*nr, MPI_INT,
               from, 999, comm, MPI_STATUS_IGNORE);
  MPI_Sendrecv(data->values+2*offset, 2*ns, MPI_DOUBLE, to, 999, data->received, 2*nr, MPI_DOUBLE,
               from, 999, comm, MPI_STATUS_IGNORE);
}

void band_collect_vectors(const BandGrid *grid, MPI_Comm comm, int order, int states,
                                 const int *lo, const int *hi, const dcomplex *src,
                                 dcomplex *dst, int firsttime)
{
  int size, rank, row, col, rows, cols;
  MPI_Comm_size(comm, &size);
  if (size==1){
    band_pack_vectors(dst, src, order, states);
    return;
  }
  double start = OpenMX_StartTimer(0);
  MPI_Comm_rank(comm, &rank);
  MPI_Comm_rank(grid->rows, &row);
  MPI_Comm_rank(grid->cols, &col);
  MPI_Comm_size(grid->rows, &rows);
  MPI_Comm_size(grid->cols, &cols);

  /* A row belongs to at most one destination. The intervals are ordered
     and may be empty at the end when fewer states than ranks are needed. */
  if (grid->local_rows<0 || grid->local_cols<0) distribution_error(comm);
  int *counts = entry_counts(size, comm);
  int *send = counts, *recv = counts+size;
  int owner = 0;
  for (int i=0; i<grid->local_rows; i++){
    int ig = band_global_index(i, grid->block, row, rows);
    if (ig>states) break;
    while (owner<size && ig>hi[owner]) owner++;
    if (owner==size || ig<lo[owner] || send[owner]>INT_MAX/2-grid->local_cols){
      fprintf(stderr, "Invalid band vector partition or MPI count.\n");
      MPI_Abort(comm, EXIT_FAILURE);
      exit(EXIT_FAILURE);
    }
    send[owner] += grid->local_cols;
  }
  double exchange = OpenMX_StartTimer(0);
  MPI_Alltoall(send, 1, MPI_INT, recv, 1, MPI_INT, comm);
  OpenMX_StopTimer(PROFILE_EXCHANGE, exchange, 0);

  int ns = 0, nr = 0;
  for (int p=0; p<size; p++){
    if (ns<send[p]) ns = send[p];
    if (nr<recv[p]) nr = recv[p];
  }
  int report = firsttime && memoryusage_fileout;
  if (report) PrintMemory("Band vector counts", 2*(size_t)size*sizeof(*counts), NULL);
  BandEntries data = entry_buffers(ns, nr, comm, report);

  for (int step=0; step<size; step++){
    int to = ring_peer(rank, step, size);
    int from = ring_peer(rank, -step, size);
    if (!send[to] && !recv[from]) continue;
    int k = 0;
    for (int i=0; i<grid->local_rows; i++){
      int ig = band_global_index(i, grid->block, row, rows);
      if (ig<lo[to] || ig>hi[to]) continue;
      for (int j=0; j<grid->local_cols; j++){
        const dcomplex value = src[(size_t)j*grid->local_rows+i];
        pack_entry(&data, k++, ig, band_global_index(j, grid->block, col, cols), value);
      }
    }
    exchange = OpenMX_StartTimer(0);
    exchange_entries(to, from, k, recv[from], &data, 0, comm);
    OpenMX_StopTimer(PROFILE_EXCHANGE, exchange, 0);
    unpack_entries(&data, recv[from], dst, lo[rank], 1, hi[rank]-lo[rank]+1, order, comm);
  }

  free(data.indices);
  free(data.values);
  free(counts);
  OpenMX_StopTimer(PROFILE_DISTRIBUTE, start, 0);
}


/* Preserve the state partition used by the density and energy matrices. */
void band_partition(int states, int ranks, int *lo, int *hi)
{
  double width = (double)states/ranks;
  for (int p=0; p<ranks; p++){
    if (ranks>states){
      lo[p] = p<states ? p+1 : 1;
      hi[p] = p<states ? p+1 : 0;
    }
    else {
      lo[p] = (int)(width*p)+1;
      hi[p] = p+1==ranks ? states : (int)(width*(p+1));
    }
  }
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
    int global = band_global_index(j, nblk, my_pcol, np_cols);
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
  double start = OpenMX_StartTimer(0);
  band_product('N', 'N', n, n, h, descH, x, descS, work, descC);
  band_product('C', 'N', n, n, x, descS, work, descC, h, descH);
  OpenMX_StopTimer(PROFILE_TRANSFORM, start, 0);
}

/* Only the requested eigenvectors have been computed. */
void band_back_transform(int n, int states, dcomplex *vectors, dcomplex *x,
                         dcomplex *result, int *cv, int *sx, int *rh)
{
  double start = OpenMX_StartTimer(0);
  band_product('T', 'T', states, n, vectors, cv, x, sx, result, rh);
  OpenMX_StopTimer(PROFILE_BACK_TRANSFORM, start, 0);
}

typedef struct {
  int owner, index;
} BandIndex;

/* Zero-based inverse of the block-cyclic mapping in band_global_index. */
static inline BandIndex band_index(int index, int width, int processes)
{
  int block = index/width;
  return (BandIndex){block%processes, (block/processes)*width + index%width};
}

static inline dcomplex spinor_entry(const SpinorBlock *source, size_t p, int conjugate)
{
  dcomplex z = source->entries ? source->entries[p]
                              : (dcomplex){source->re[p], source->im ? source->im[p] : 0.0};
  if (conjugate) z.i = -z.i;
  return z;
}

/* Map H11, H22, H12 and H12^H, or two copies of the overlap transform.
   Write locally owned entries while counting remote destinations. Only
   the packing pass uses the cursors and the communication buffers. */
static void map_spinor(enum BandMatrix kind, const SpinorBlock *blocks, int n,
                       dcomplex *result, int rank, int *counts, size_t *cursor,
                       BandEntries *data, MPI_Comm comm)
{
  int parts = kind==BAND_OVERLAP ? 2 : 4;
  for (int part=0; part<parts; part++){
    const int conjugate = part==3;
    const SpinorBlock *src = blocks + (kind==BAND_OVERLAP ? 0 : conjugate ? 2 : part);
    for (int j=0; j<na_cols; j++){
      int col = counts ? band_global_index(j, nblk, my_pcol, np_cols)-1 : j;
      for (int i=0; i<na_rows; i++){
        int row = counts ? band_global_index(i, nblk, my_prow, np_rows)-1 : i;
        int r = conjugate ? col+n : (part==1 ? row+n : row);
        int c = conjugate ? row : (part==0 ? col : col+n);
        size_t p = (size_t)j*na_rows+i;
        int owner = rank;
        if (counts){
          BandIndex a = band_index(r, nblk2, np_rows2);
          BandIndex b = band_index(c, nblk2, np_cols2);
          owner = a.owner*np_cols2 + b.owner;
          r = a.index;
          c = b.index;
        }
        if (owner==rank){
          if ((unsigned)r>=(unsigned)na_rows2 || (unsigned)c>=(unsigned)na_cols2)
            distribution_error(comm);
          if (!cursor) result[(size_t)c*na_rows2+r] = spinor_entry(src, p, conjugate);
          continue;
        }
        if (!cursor){
          if (counts[owner]==INT_MAX/2) distribution_error(comm);
          counts[owner]++;
          continue;
        }
        dcomplex z = spinor_entry(src, p, conjugate);
        pack_entry(data, cursor[owner]++, r, c, z);
      }
    }
  }
}

void band_spinor_matrix(enum BandMatrix kind, const SpinorBlock *blocks,
                        dcomplex *result, MPI_Comm comm)
{
  int rank, size, n = 0;
  MPI_Comm_rank(comm, &rank);
  MPI_Comm_size(comm, &size);
  for (int a=1; a<=atomnum; a++){
    int width = band_orbitals(a);
    if (width<0 || width>INT_MAX/2-n) distribution_error(comm);
    n += width;
  }
  if (!n) return;
  const size_t limit = SIZE_MAX / sizeof(*result);
  if (na_rows<0 || na_cols<0 || na_rows2<0 || na_cols2<0 ||
      (na_rows2 && na_cols2 && !result) ||
      (na_cols2 && (size_t)na_rows2>limit/na_cols2) ||
      (na_cols && (size_t)na_rows>limit/na_cols)) distribution_error(comm);
  if (size==1 && (na_rows!=n || na_cols!=n || na_rows2!=2*n || na_cols2!=2*n))
    distribution_error(comm);
  if (kind==BAND_OVERLAP && na_rows2 && na_cols2)
    memset(result, 0, (size_t)na_rows2*na_cols2*sizeof(*result));
  if (size==1){
    map_spinor(kind, blocks, n, result, rank, NULL, NULL, NULL, comm);
    return;
  }

  if (nblk<=0 || nblk2<=0 || np_rows<=0 || np_cols<=0 || np_rows2<=0 || np_cols2<=0 ||
      (int64_t)np_rows*np_cols!=size || (int64_t)np_rows2*np_cols2!=size)
    distribution_error(comm);
  int *send = entry_counts(size, comm);
  int *recv = send+size;
  map_spinor(kind, blocks, n, result, rank, send, NULL, NULL, comm);
  MPI_Alltoall(send, 1, MPI_INT, recv, 1, MPI_INT, comm);
  size_t *cursor = Force_Buffer(size, sizeof(*cursor), 0);
  size_t total = 0, largest = 0;
  for (int p=0; p<size; p++){
    cursor[p] = total;
    if ((size_t)send[p]>SIZE_MAX-total) distribution_error(comm);
    total += send[p];
    if (largest<(size_t)recv[p]) largest = recv[p];
  }
  BandEntries data = entry_buffers(total, largest, comm, 0);
  if (total) map_spinor(kind, blocks, n, result, rank, send, cursor, &data, comm);
  for (int step=1; step<size; step++){
    int to = ring_peer(rank, step, size), from = ring_peer(rank, -step, size);
    exchange_entries(to, from, send[to], recv[from], &data, cursor[to]-send[to], comm);
    unpack_entries(&data, recv[from], result, 0, 0, na_rows2, na_cols2, comm);
  }
  free(data.values);
  free(data.indices);
  free(cursor);
  free(send);
}

/* Local index of every orbital along one matrix dimension. A negative
   entry denotes an orbital owned by another process. */
static void orbital_map(int *map, int n, int processes, int coordinate)
{
  for (int i=0; i<n; i++){
    BandIndex position = band_index(i, nblk, processes);
    map[i] = position.owner==coordinate ? position.index : -1;
  }
}

/* The input follows the atom, neighbor, row and column order of Get_OneD_HS_Col. */
void band_build(const int *offset, const int *atoms, double k1, double k2, double k3,
                const BandBlock *blocks, int count)
{
  double start = OpenMX_StartTimer(0);
  size_t bytes = (size_t)na_rows*na_cols*sizeof(dcomplex);
  for (int m=0; m<count; m++){
    if (!blocks[m].imaginary) memset(blocks[m].matrix, 0, bytes);
  }
  int n = 0;
  for (int a=1; a<=atomnum; a++) n += band_orbitals(a);
  int *row_map = Force_Buffer(2*(size_t)n, sizeof(*row_map), 0), *col_map = row_map+n;
  orbital_map(row_map, n, np_rows, my_prow);
  orbital_map(col_map, n, np_cols, my_pcol);
  BandDensityBlock pair = {0};
  while (band_next_block(&pair, atoms, atomnum)){
    int rows = pair.rows, cols = pair.cols;
    const int *row = row_map+offset[pair.atom]-1, *col = col_map+offset[pair.other]-1;
    /* Local indices increase with the global index. Equal spans therefore
       mean that this process stores every row of the block contiguously. */
    int contiguous = row[0]>=0 && row[rows-1]==row[0]+rows-1;
    dcomplex phase = band_density_phase(pair.atom, pair.h, k1, k2, k3);
    for (int m=0; m<count; m++){
      /* An imaginary source is multiplied by i times the phase. */
      double re = blocks[m].imaginary ? -phase.i : phase.r;
      double im = blocks[m].imaginary ? phase.r : phase.i;
      const double *values = blocks[m].values+pair.start;
      for (int j=0; j<cols; j++){
        if (col[j]<0) continue;
        dcomplex *column = blocks[m].matrix+(size_t)col[j]*na_rows;
        if (contiguous){
          dcomplex *target = column+row[0];
          for (int i=0; i<rows; i++){
            double value = values[(size_t)i*cols+j];
            target[i].r += value*re;
            target[i].i += value*im;
          }
        }
        else {
          for (int i=0; i<rows; i++){
            if (row[i]<0) continue;
            double value = values[(size_t)i*cols+j];
            column[row[i]].r += value*re;
            column[row[i]].i += value*im;
          }
        }
      }
    }
  }
  free(row_map);
  OpenMX_StopTimer(PROFILE_ASSEMBLE, start, 0);
}

/* Use the same contiguous k-point allocation for both spin treatments.
   With more ranks than points the caller has already split the groups. */
int band_distribute(int total, MPI_Comm spins, int group, const int *roots,
                    int *owners, int *first, int *local)
{
  int ranks, rank, maximum;
  MPI_Comm_rank(spins, &rank);
  MPI_Comm_size(spins, &ranks);
  if (ranks<total){
    int begin = 0;
    for (int r=0; r<ranks; r++){
      int end = (int)(((int64_t)(r+1)*total)/ranks);
      for (int k=begin; k<end; k++) owners[k] = r;
      if (r==rank){
        *first = begin;
        *local = end-begin;
      }
      begin = end;
    }
  }
  else {
    *first = group;
    *local = 1;
    memcpy(owners, roots, (size_t)total*sizeof(*owners));
  }
  MPI_Allreduce(local, &maximum, 1, MPI_INT, MPI_MAX, mpi_comm_level1);
  return maximum;
}

void collinear_bond_energy(double *****density, double *****hamiltonian, double energy[2])
{
  double local[2] = {0};
  BandDensityBlock pair = {0};
  while (band_next_block(&pair, M2G, Matomnum)){
    for (int spin=0; spin<=SpinP_switch; spin++){
      double **d = density[spin][pair.index][pair.h];
      double **a = hamiltonian[spin][pair.index][pair.h];
      for (int i=0; i<pair.rows; i++)
        for (int j=0; j<pair.cols; j++) local[spin] += d[i][j]*a[i][j];
    }
  }
  MPI_Allreduce(local, energy, SpinP_switch+1, MPI_DOUBLE, MPI_SUM, mpi_comm_level1);
  if (!SpinP_switch) energy[1] = energy[0];
}

static double occupation(enum BandSpin mode, double energy, int spin, int state,
                         double mu, double beta)
{
  double x = (energy-mu)*beta;
  if (x<=-60.0) x = -60.0;
  if (x>=60.0) x = 60.0;
  if (mode==BAND_NONCOLLINEAR) return FermiFunc_NC(x, state);
  return FermiFunc(x,spin,state,NULL,NULL);
}

static double band_final_occupation(enum BandSpin mode, double energy, int spin, int state)
{
  double mu = mode==BAND_COLLINEAR && xanes_calc==1 ? ChemP_XANES[spin] : ChemP;
  return occupation(mode, energy, spin, state, mu, Beta);
}

/* An explicitly emptied state can precede occupied states. Only a
   monotone Fermi distribution permits truncation at the first small
   occupation. Include that state in the sum as in the original solver. */
int band_weight_vectors(enum BandSpin mode, int spin, int first, int last,
                        int rows, int stride, int truncate, double weight,
                        const double *energy, dcomplex *vectors)
{
  if (last<first) return 0;
  for (int k=first; k<=last; k++){
    double f = band_final_occupation(mode, energy[k], spin, k);
    double factor = sqrt(weight*f);
    for (int i=0; i<rows; i++){
      dcomplex *v = vectors+(size_t)i*stride+(k-first);
      v->r *= factor;
      v->i *= factor;
    }
    if (truncate && !empty_occupation_flag && f<1.0e-13) return k-first+1;
  }
  return last-first+1;
}

/* Keep the trial search in k-point order and the final search in spin
   order. XANES supplies an electron target for each independent spin. */
double band_occupations(enum BandSpin mode, int points, int states, double ***eigen,
                        const int *weights, double sum, double charge, double energy[2])
{
  const int collinear = mode==BAND_COLLINEAR;
  const int spins = collinear ? SpinP_switch+1 : 1;
  const int separate = collinear && xanes_calc==1;
  const int multiplicity = collinear && spins==1 ? 2 : 1;
  const double temperatures[] = {1.0/kB/(3000.0/eV2Hartree), Beta};
  double number = 0.0;

  /* Population filtering requires arrays unavailable in the band solver. */
  if (collinear && empty_states_flag==1){
    fprintf(stderr, "empty.states.flag requires orbital populations unavailable in the collinear band solver.\n");
    MPI_Abort(mpi_comm_level1, EXIT_FAILURE);
    exit(EXIT_FAILURE);
  }

  for (int channel=0; channel<(separate ? spins : 1); channel++){
    for (int stage=separate ? 1 : 0; stage<2; stage++){
      int channels = separate ? 1 : spins;
      double high = 20.0, low = -20.0;
      for (int iter=0; iter<1000; iter++){
        if (separate || !stage || iter>0) ChemP = 0.5*(high+low);
        number = 0.0;
        for (int outer=0; outer<(stage ? channels : points); outer++){
          for (int inner=0; inner<(stage ? points : channels); inner++){
            int spin = channel+(stage ? outer : inner);
            int k = stage ? inner : outer;
            for (int l=1; l<=states; l++){
              double f = occupation(mode,eigen[spin][k][l],spin,l,ChemP,temperatures[stage]);
              number += f*weights[k];
            }
          }
        }
        number = multiplicity*number/sum;
        double diff = separate ? HOMO_XANES[channel]-number : charge-number-system_charge;
        if (diff>=0.0) low = ChemP;
        else high = ChemP;
        if (fabs(diff)<1.0e-12) break;
      }
    }
    if (separate){
      ChemP_XANES[channel] = ChemP;
      Cluster_HOMO[channel] = HOMO_XANES[channel];
    }
  }
  if (separate) ChemP = 0.5*(ChemP_XANES[0]+ChemP_XANES[1]);
  if (Solver==4 && TRAN_ChemP_Band==0) ChemP = 0.5*(ChemP_e[0]+ChemP_e[1]);

  energy[0] = energy[1] = 0.0;
  for (int spin=0; spin<spins; spin++){
    for (int k=0; k<points; k++){
      for (int l=1; l<=states; l++){
        double value = eigen[spin][k][l];
        energy[spin] += band_final_occupation(mode,value,spin,l)*value*weights[k];
      }
    }
    energy[spin] /= sum;
  }
  if (multiplicity==2) energy[1] = energy[0];
  Uele = energy[0]+energy[1];
  if (2<=level_stdout){
    int rank;
    MPI_Comm_rank(mpi_comm_level1,&rank);
    printf("myid0=%2d ChemP=%lf, Eele0[0]=%lf, Eele0[1]=%lf\n",rank,ChemP,energy[0],energy[1]);
  }
  return number;
}

double band_window(double energy)
{
  const double *range = CWF_disentangling_Erange;
  if (CWF_WindowF_switch==0)
    return weight_CWF2(energy, ChemP, range[1], range[2], range[0], range[3]);

  double b0 = 1.0/CWF_disentangling_smearing_kBT0;
  double b1 = 1.0/CWF_disentangling_smearing_kBT1;
  double e0 = range[0]+ChemP, e1 = range[1]+ChemP;
  return (1.0/(exp(b0*(e0-energy))+1.0))*(1.0/(exp(b1*(energy-e1))+1.0))
        +CWF_disentangling_smearing_bound;
}

typedef struct {
  size_t start;
  int next;
  dcomplex phase;
} DensityImage;

/* The state sum depends on the ordered pair of basis atoms. Only its
   Bloch phase and the destination offset depend on the periodic image. */
static void project_pair(const BandProjection *input, size_t left, size_t right,
                         int rows, int cols, const DensityImage *images, int head,
                         double *work, double weight, double *density,
                         double *imaginary, double *weighted)
{
  const size_t count = (size_t)rows*cols;
  double *re = work, *im = re+count, *er = im+count, *ei = er+count;
  for (int i=0; i<rows; i++){
    size_t a = (left+i)*input->stride;
    for (int j=0; j<cols; j++){
      size_t b = (right+j)*input->stride, p = (size_t)i*cols+j;
      double r = 0.0, v = 0.0, e = 0.0, f = 0.0;
      for (int k=0; k<input->states; k++){
        if (input->real_vectors){
          r += input->real_vectors[a+k]*input->real_vectors[b+k]*input->window[k];
          continue;
        }
        dcomplex x = input->left[a+k], y = input->right[b+k];
        double real = x.r*y.r+x.i*y.i, imag = x.r*y.i-x.i*y.r;
        double w = input->window ? input->window[k] : 1.0;
        r += real*w;
        v += imag*w;
        if (weighted){
          e += real*input->energy[k];
          f += imag*input->energy[k];
        }
      }
      re[p] = r;
      im[p] = v;
      if (weighted){
        er[p] = e;
        ei[p] = f;
      }
    }
  }

  for (int h=head; h>=0; h=images[h].next){
    const size_t start = images[h].start;
    dcomplex phase = images[h].phase;
#pragma omp simd
    for (size_t p=0; p<count; p++){
      density[start+p] += weight*(phase.r*re[p]-phase.i*im[p]);
      if (imaginary) imaginary[start+p] += phase.r*im[p]+phase.i*re[p];
      if (weighted) weighted[start+p] += phase.r*er[p]-phase.i*ei[p];
    }
  }
}

/* Return the number of orbital blocks contracted, including on-site blocks.
   Keep the original packed order and the order of k points within each sum. */
size_t band_project_density(const BandProjection *input, const int *offset,
                            double k1, double k2, double k3, double weight,
                            double *density, double *imaginary, double *weighted)
{
  if (input->states<=0 || atomnum<=0) return 0;
  double start = OpenMX_StartTimer(0);
  size_t contractions = 0, width = 0, neighbors = 0;
  size_t *starts = Force_Buffer((size_t)atomnum+1, sizeof(*starts), 0);
  BandDensityBlock cursor = {0};
  while (band_next_density_block(&cursor)){
    if (cursor.h) continue;
    int a = cursor.atom;
    starts[a] = cursor.start;
    if ((size_t)cursor.rows>width) width = cursor.rows;
    if ((size_t)FNAN[a]>neighbors) neighbors = FNAN[a];
  }

  /* Each center owns a disjoint interval in the packed matrices. The
     state sum, image order and k-point accumulation stay serial per entry. */
  int workers = omp_get_max_threads();
  if (workers>atomnum) workers = atomnum;
#pragma omp parallel num_threads(workers) if(workers>1) reduction(+:contractions)
  {
    int *heads = Force_Buffer((size_t)atomnum+1, sizeof(*heads), 1);
    DensityImage *images = Force_Buffer(neighbors+1, sizeof(*images), 0);
    double *work = Force_Buffer(width, 4*width*sizeof(*work), 0);
#pragma omp for schedule(static)
    for (int a=1; a<=atomnum; a++){
      BandDensityBlock pair = {.index=a-1, .start=starts[a]};
      while (band_next_block(&pair,NULL,a)){
        int b = pair.other, h = pair.h;
        images[h].start = pair.start;
        images[h].phase = input->real_vectors ? (dcomplex){1.0, 0.0}
                                             : band_density_phase(a,h,k1,k2,k3);
        images[h].next = heads[b]-1;
        heads[b] = h+1;
      }
      /* A neighbor can have several nonconsecutive periodic images. */
      for (int j=0; j<=FNAN[a]; j++){
        int other = natn[a][j];
        if (!heads[other]) continue;
        project_pair(input, offset[a]-1, offset[other]-1, pair.rows, band_orbitals(other),
                     images, heads[other]-1, work, weight, density, imaginary, weighted);
        heads[other] = 0;
        contractions++;
      }
    }
    free(work);
    free(images);
    free(heads);
  }
  free(starts);
  OpenMX_StopTimer(PROFILE_BAND_DENSITY, start, 0);
  return contractions;
}

/* CWF molecular orbitals use the unweighted eigenvectors and the same
   inversion weights as the occupation search. A distributed state block
   is packed by column, whereas a complete local matrix has stride n. */
void add_partial_density(PartialDensity partial, int slot, int first, int last,
                         int stride, double k1, double k2, double k3, double weight,
                         const double *energy, const dcomplex *vectors,
                         const double *real_vectors)
{
  /* A single rank processes both spins consecutively. Each spin starts
     a new sum at its first local k point, including on empty state ranks. */
  if (slot==0) memset(partial.values, 0, (size_t)partial.count*sizeof(double));
  if (last<first) return;
  for (int k=first; k<=last; k++) partial.window[k-first] = band_window(energy[k]);

  BandProjection input = {last-first+1, stride, vectors, vectors, real_vectors,
                          partial.window, NULL};
  band_project_density(&input, partial.offset, k1, k2, k3, weight, partial.values, NULL, NULL);
}

static void store_density(int spin, int rank, const DensityChannel *channels, int count,
                          int remote)
{
  BandDensityBlock pair = {0};
  while (band_next_density_block(&pair)){
    if (G2ID[pair.atom]!=rank) continue;
    int local = F_G2M[pair.atom];
    for (int c=0; c<count; c++){
      double **block = channels[c].matrix[spin][local][pair.h];
      const double *values = remote ? channels[c].scratch : channels[c].values;
      for (int i=0; i<pair.rows; i++)
        memcpy(block[i], values+pair.start+(size_t)i*pair.cols, (size_t)pair.cols*sizeof(double));
    }
  }
}

/* Reduce each packed channel in place. Only split spin groups exchange
   matrices, using the same global atom order on both roots. */
void finish_density(DensityGroup group, int spin, const DensityChannel *channels,
                    int count, double *timing)
{
  double start, reduced, stored, end;
  if (timing) dtime(&start);
  for (int c=0; c<count; c++)
    MPI_Allreduce(MPI_IN_PLACE, channels[c].values, group.size, MPI_DOUBLE, MPI_SUM, group.group);
  if (timing) dtime(&reduced);
  store_density(spin, group.rank, channels, count, 0);
  if (timing) dtime(&stored);

  if (group.roots){
    int peer = group.roots[1-spin];
    for (int c=0; c<count; c++){
      if (group.rank==group.roots[spin])
        MPI_Sendrecv(channels[c].values, group.size, MPI_DOUBLE, peer, 999,
                     channels[c].scratch, group.size, MPI_DOUBLE, peer, 999,
                     mpi_comm_level1, MPI_STATUS_IGNORE);
      MPI_Bcast(channels[c].scratch, group.size, MPI_DOUBLE, 0, group.group);
    }
    store_density(1-spin, group.rank, channels, count, 1);
  }
  if (timing){
    dtime(&end);
    timing[0] += reduced-start;
    timing[1] += stored-reduced;
    timing[2] += end-stored;
  }
}

/* Regular meshes use half-step offsets. Gamma-centered grids follow
   the original implementation by N. Yamaguchi. */
static double mesh_axis(int i, int count, double shift)
{
  if (count==1) return 0.0;
  if (way_of_kpoint!=3){
    double regular = -0.5+(2.0*i+1.0)/(2.0*count);
    return way_of_kpoint==1 ? regular+shift : regular;
  }
  return (double)i/count+shift;
}

int band_mesh(enum BandSpin spin, int ni, int nj, int nk, int ***map,
              int *weights, double **axis, double *sum)
{
  int count = 0;
  /* A scalar multiplicity cannot reconstruct the spinor density at
     symmetry-related points. Use the full Monkhorst-Pack mesh there. */
  if (way_of_kpoint==2 && spin==BAND_COLLINEAR){
    /* Explicit special points are generated by Input_std. */
    count = num_non_eq_kpt;
    if (weights){
      for (int p=0; p<count; p++){
        axis[0][p] = NE_KGrids1[p];
        axis[1][p] = NE_KGrids2[p];
        axis[2][p] = NE_KGrids3[p];
        weights[p] = NE_T_k_op[p];
      }
    }
  }
  else {
    const int dims[] = {ni,nj,nk};
    const double shifts[] = {Shift_K_Point,-Shift_K_Point,2.0*Shift_K_Point};
    for (int i=0; i<ni; i++){
      for (int j=0; j<nj; j++){
        for (int k=0; k<nk; k++){
          int weight = 1;
          if (spin==BAND_COLLINEAR){
            int a, b, c;
            if (way_of_kpoint==1) k_inversion(i,j,k,ni,nj,nk,&a,&b,&c);
            else {
              a = i ? ni-i : 0;
              b = j ? nj-j : 0;
              c = k ? nk-k : 0;
            }
            /* Keep the first of each inversion pair and each fixed point. */
            if (i!=a) weight = i<a ? 2 : 0;
            else if (j!=b) weight = j<b ? 2 : 0;
            else if (k!=c) weight = k<c ? 2 : 0;
          }
          map[i][j][k] = weight;
          if (!weight) continue;
          if (weights){
            axis[0][count] = mesh_axis(i, ni, shifts[0]);
            axis[1][count] = mesh_axis(j, nj, shifts[1]);
            axis[2][count] = mesh_axis(k, nk, shifts[2]);
            weights[count] = weight;
          }
          count++;
        }
      }
    }
    if (weights && MYID_MPI_COMM_WORLD==Host_ID && level_stdout>0){
      for (int d=0; d<3; d++){
        printf(" KGrids%d: ", d+1);
        for (int i=0; i<dims[d]; i++) printf("%9.5f ", mesh_axis(i, dims[d], shifts[d]));
        printf("\n");
      }
      fflush(stdout);
    }
  }
  if (sum){
    *sum = 0.0;
    for (int p=0; p<count; p++) *sum += weights[p];
  }
  return count;
}
