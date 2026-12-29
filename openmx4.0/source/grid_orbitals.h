#ifndef OPENMX_GRID_ORBITALS_H
#define OPENMX_GRID_ORBITALS_H

#include "cpu_dispatch.h"

/* Contracted orbitals are indexed by orbital and then point. Ordinary
   orbitals use point-major storage. Received rows follow overlap order. */
typedef struct {
  Type_Orbs_Grid **values;
  const int *indices;
} GridOrbitals;

static inline GridOrbitals grid_neighbor(int rank, int atom, int h, int neighbor,
                                         int contracted)
{
  if (!contracted && G2ID[neighbor]!=rank)
    return (GridOrbitals){Orbs_Grid_FNAN[atom][h], NULL};
  int other = F_G2M[neighbor];
  return (GridOrbitals){contracted ? COrbs_Grid[other] : Orbs_Grid[other],
                        GListTAtoms2[atom][h]};
}

static inline int grid_point(GridOrbitals orbitals, int overlap)
{
  return orbitals.indices ? orbitals.indices[overlap] : overlap;
}

static inline const Type_Orbs_Grid *grid_row(GridOrbitals orbitals, int overlap)
{
  return orbitals.values[grid_point(orbitals, overlap)];
}

enum { DensityBlock = 16 };
typedef double GridOrbitalBlock[DensityBlock];

static inline int grid_block_size(int first, int points)
{
  return points-first < DensityBlock ? points-first : DensityBlock;
}

/* Repeat a valid point in inactive lanes of the last block. */
static inline void load_orbitals(GridOrbitalBlock *dest, GridOrbitals source,
                                 int contracted, int orbitals, int first, int count)
{
  for (int lane=0; lane<DensityBlock; lane++){
    int point = grid_point(source, first+(lane<count ? lane : 0));
    for (int i=0; i<orbitals; i++)
      dest[i][lane] = contracted ? source.values[i][point] : source.values[point][i];
  }
}

/* Density and its derivatives contract the same matrix row. Vectorize
   across independent points while keeping the order of the orbitals. */
OPENMX_INLINE void contract_grid_row(GridOrbitalBlock row, int cols,
                                    const GridOrbitalBlock *right, const double *matrix)
{
  for (int lane=0; lane<DensityBlock; lane++) row[lane] = 0.0;
  for (int j=0; j<cols; j++){
#pragma omp simd
    for (int lane=0; lane<DensityBlock; lane++)
      row[lane] += right[j][lane]*matrix[j];
  }
}
#endif
