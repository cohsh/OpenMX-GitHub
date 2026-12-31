#ifndef OPENMX_GRID_ORBITALS_H
#define OPENMX_GRID_ORBITALS_H

#include <stddef.h>

/* Orbitals of one atom at the overlap points of a pair. The table has a
   row for each point. The rows of a remote neighbor follow overlap order. */
typedef struct {
  Type_Orbs_Grid **values;
  const int *indices;
  int count;
} GridOrbitals;

static inline GridOrbitals grid_center(int atom, int h, int contracted, int count)
{
  return (GridOrbitals){contracted ? COrbs_Grid[atom] : Orbs_Grid[atom],
                        GListTAtoms1[atom][h], count};
}

static inline GridOrbitals grid_neighbor(int rank, int atom, int h, int contracted, int count)
{
  int neighbor = natn[M2G[atom]][h];
  if (!contracted && G2ID[neighbor]!=rank)
    return (GridOrbitals){Orbs_Grid_FNAN[atom][h], NULL, count};
  int other = F_G2M[neighbor];
  return (GridOrbitals){contracted ? COrbs_Grid[other] : Orbs_Grid[other],
                        GListTAtoms2[atom][h], count};
}

static inline const Type_Orbs_Grid *grid_row(GridOrbitals orbitals, int point)
{
  return orbitals.values[orbitals.indices ? orbitals.indices[point] : point];
}

/* Differentiate the orbitals of a local atom with respect to the position of
   each of its grid points. A point has the x derivatives of all orbitals, then
   the y and z derivatives. An enclosing parallel region shares the points. */
void grid_gradients(int atom, double *gradient);

/* A visit of one atom pair. The reverse pair has the same overlap points
   with its orbitals exchanged, so the visit also serves that block if the
   other atom is given. */
typedef struct {
  int atom, h, other, reverse;
} GridPair;

/* List the visits of the local atoms in the order of their neighbors. */
GridPair *grid_pairs(int rank, int *count);

/* The packed orbitals of one block of points stay in the first cache levels. */
enum { GridBlockValues = 8192 };

static inline int grid_block_points(int values)
{
  return values<GridBlockValues ? GridBlockValues/values : 1;
}

static inline int grid_block_size(int first, int points, int block)
{
  return points-first < block ? points-first : block;
}

/* Aligned storage for a block of points with the given number of values each. */
double *grid_workspace(size_t values);

/* Copy overlap points to consecutive rows of double precision orbitals. */
void pack_orbitals(double *dest, GridOrbitals source, int first, int count);

/* Put a block of overlap points into consecutive rows of functions. */
typedef void (*PackRows)(double *dest, const void *source, int first, int count);

/* Integrate such functions with the orbitals of the neighbor over all overlap
   points. The sum has a row of neighbor orbitals for each function. The
   workspace holds the values of a block for both. */
void integrate_rows(double *sum, int functions, PackRows pack, const void *source,
                    GridOrbitals right, int points, double *work);

/* Multiply the orbitals of each point in a block by a matrix that holds
   one row of the given width per orbital. */
void multiply_orbitals(double *result, double *matrix, int width,
                       GridOrbitals source, int first, int count, double *packed);
#endif
