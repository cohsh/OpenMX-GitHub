#ifndef OPENMX_BAND_SOLVER_H
#define OPENMX_BAND_SOLVER_H

#include <stddef.h>

/* Include after openmx_common.h. The caller owns the parent communicator. */
enum BandMatrix { BAND_OVERLAP, BAND_HAMILTONIAN };
enum BandSpin { BAND_COLLINEAR, BAND_NONCOLLINEAR };

typedef struct {
  MPI_Comm rows, cols;
  int row_comm, col_comm, world;
  int local_rows, local_cols, block, two_stage;
  int solves;
  double seconds;
} BandGrid;

BandGrid band_grid_open(MPI_Comm comm, int row, int col, int local_rows,
                        int local_cols, int block, enum BandSpin mode);
void band_grid_close(BandGrid *grid);
void band_solve_complex(BandGrid *grid, enum BandMatrix kind, int n, int states,
                        dcomplex *matrix,
                        double *eigenvalues, dcomplex *vectors);

/* One owner per fixed-geometry SCF loop. Vector contents are valid only
   within the current iteration. The overlap basis survives iterations. */
typedef struct BandCache {
  int points, spins, basis, order, states, iteration, reuse_overlap;
  size_t vector_size, overlap_size;
  dcomplex *vectors, *overlap;
} BandCache;

void band_prepare(BandCache *cache, int iteration, int basis, int order,
                  int states, int spins, int points, MPI_Comm comm);
void band_release(BandCache *cache);
int band_vectors_ready(const BandCache *cache);
int band_has_overlap(const BandCache *cache);
dcomplex *band_vectors(BandCache *cache, int spin, int point);
dcomplex *band_overlap(BandCache *cache, int point);
void band_pack_vectors(dcomplex *packed, const dcomplex *src, int n, int states);
void band_unpack_vectors(dcomplex *dest, const dcomplex *packed, int n, int states);

void band_overlap_basis(int n, dcomplex *vectors, double *values,
                        double *spectrum, enum BandSpin mode);
void band_transform_block(int n, dcomplex *x, dcomplex *h, dcomplex *work);
void band_back_transform(int n, int states, dcomplex *vectors, dcomplex *x,
                         dcomplex *result, int *cv, int *sx, int *rh);

void band_collect_vectors(const BandGrid *grid, MPI_Comm comm, int order, int states,
                                 const int *lo, const int *hi, const dcomplex *src,
                                 dcomplex *dst, int firsttime);
void band_partition(int states, int ranks, int *lo, int *hi);

typedef struct {
  const double *values;
  dcomplex *matrix;
  int imaginary;
} BandBlock;

void band_build(const int *offset, const int *atoms, double k1, double k2, double k3,
                const BandBlock *blocks, int count);

int band_distribute(int total, MPI_Comm spins, int group, const int *roots,
                    int *owners, int *first, int *local);
double band_window(double energy);

int band_mesh(enum BandSpin spin, int ni, int nj, int nk, int ***map,
              int *weights, double **axis, double *sum);
#endif
