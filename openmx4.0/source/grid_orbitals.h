#ifndef OPENMX_GRID_ORBITALS_H
#define OPENMX_GRID_ORBITALS_H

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
#endif
