#ifndef OPENMX_BAND_SOLVER_H
#define OPENMX_BAND_SOLVER_H

#include <math.h>
#include <stddef.h>

/* Include after openmx_common.h. The caller owns the parent communicator. */
enum BandMatrix { BAND_OVERLAP, BAND_HAMILTONIAN };
enum BandSpin { BAND_COLLINEAR, BAND_NONCOLLINEAR };

/* Band matrices use interleaved entries. Cluster matrices store the
   components separately, with no imaginary part for the overlap. */
typedef struct {
  const dcomplex *entries;
  const double *re, *im;
} SpinorBlock;

void band_spinor_matrix(enum BandMatrix kind, const SpinorBlock *blocks,
                        dcomplex *result, MPI_Comm comm);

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
  int points, spins, iteration;
  int layout[5];  /* first point, basis, matrix order, state count and budget */
  int vectors_ready, overlap_points, complete_overlap, reuse_overlap;
  size_t vector_size, overlap_size;
  dcomplex *vectors, *overlap;
} BandCache;

void band_prepare(BandCache *cache, int iteration, int basis, int order,
                  int states, int spins, int first, int points, MPI_Comm comm);
void band_release(BandCache *cache);
int band_vectors_ready(const BandCache *cache);
dcomplex *band_vectors(BandCache *cache, int spin, int point);

/* A second spin on this rank and a density replay both follow the initial
   solve at every local point. Gathering is collective, solving is local. */
typedef struct {
  dcomplex *transform;
  int build;
} BandOverlap;

int band_gather_overlap(const BandCache *cache, int repeated);
BandOverlap band_overlap(const BandCache *cache, int point, int repeated, dcomplex *scratch);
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
void collinear_bond_energy(double *****density, double *****hamiltonian, double energy[2]);
double band_occupations(enum BandSpin mode, int points, int states, double ***eigen,
                        const int *weights, double sum, double charge, double energy[2]);
int band_weight_vectors(enum BandSpin mode, int spin, int first, int last,
                        int rows, int stride, int truncate, double weight,
                        const double *energy, dcomplex *vectors);
double band_window(double energy);

static inline void band_coordinates(double *const axes[3], int slot, double point[3])
{
  for (int axis=0; axis<3; axis++) point[axis] = axes[axis][slot];
}

static inline int band_orbitals(int atom)
{
  return Spe_Total_CNO[WhatSpecies[atom]];
}

/* Visit an ordered list of atoms or use global order for packed densities.
   Start with a zero-initialized block and include each on-site pair. */
typedef struct {
  int index, atom, h, other, rows, cols;
  size_t start;
} BandDensityBlock;

static inline int band_next_block(BandDensityBlock *block, const int *order, int count)
{
  block->start += (size_t)block->rows*block->cols;
  if (!block->atom || ++block->h>FNAN[block->atom]){
    if (++block->index>count) return 0;
    block->atom = order ? order[block->index] : block->index;
    block->h = 0;
    block->rows = band_orbitals(block->atom);
  }
  block->other = natn[block->atom][block->h];
  block->cols = band_orbitals(block->other);
  return 1;
}

static inline int band_next_density_block(BandDensityBlock *block)
{
  return band_next_block(block, NULL, atomnum);
}

static inline dcomplex band_density_phase(int atom, int h, double k1, double k2, double k3)
{
  int cell = ncn[atom][h];
  double angle = 2.0*PI*(k1*atv_ijk[cell][1]+k2*atv_ijk[cell][2]+k3*atv_ijk[cell][3]);
  return (dcomplex){cos(angle), sin(angle)};
}

typedef struct {
  int count;
  double *values, *window;
  const int *offset;
} PartialDensity;

typedef struct {
  int rank, size;
  MPI_Comm group;
  const int *roots;
} DensityGroup;

typedef struct {
  double *****matrix;
  double *values, *scratch;
} DensityChannel;

/* Column-major eigenstates. The state range starts at zero in all arrays.
   A real cluster supplies real_vectors instead of the two spin blocks. */
typedef struct {
  int states, stride;
  const dcomplex *left, *right;
  const double *real_vectors, *window, *energy;
} BandProjection;

size_t band_project_density(const BandProjection *input, const int *offset,
                            double k1, double k2, double k3, double weight,
                            double *density, double *imaginary, double *weighted);

void add_partial_density(PartialDensity partial, int slot, int first, int last,
                         int stride, double k1, double k2, double k3, double weight,
                         const double *energy, const dcomplex *vectors,
                         const double *real_vectors);
void finish_density(DensityGroup group, int spin, const DensityChannel *channels,
                    int count, double *timing);

int band_mesh(enum BandSpin spin, int ni, int nj, int nk, int ***map,
              int *weights, double **axis, double *sum);
#endif
