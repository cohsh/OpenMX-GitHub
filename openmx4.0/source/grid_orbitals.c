/* Products of orbitals on the real space grid with blocks of matrices. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "openmx_common.h"
#include "lapack_prototypes.h"
#include "force_density.h"
#include "cpu_dispatch.h"
#include "atom_grid.h"
#include "basis_functions.h"
#include "grid_orbitals.h"

void grid_gradients(int atom, double *gradient)
{
  const int global = M2G[atom], species = WhatSpecies[global];
  const int orbitals = Spe_Total_CNO[species];
  double **contraction = Global_Cnt_kind ? CntCoes[atom] : NULL;
#pragma omp for
  for (int p=0; p<GridN_Atom[global]; p++){
    double delta[3], values[orbitals], *chi[4] = {values};
    for (int axis=0; axis<3; axis++) chi[axis+1] = gradient+(3*(size_t)p+axis)*orbitals;
    atom_grid_displacement(atom, p, delta);
    basis_gradients(species, contraction, delta, chi);
  }
}

/* Both members of a pair reach the same decision about its visit. */
GridPair *grid_pairs(int rank, int *count)
{
  size_t neighbors = 1;
  for (int atom=1; atom<=Matomnum; atom++) neighbors += FNAN[M2G[atom]]+1;
  GridPair *pairs = Force_Buffer(neighbors, sizeof(*pairs), 0), *next = pairs;
  for (int atom=1; atom<=Matomnum; atom++){
    const int global = M2G[atom];
    for (int h=0; h<=FNAN[global]; h++){
      const int neighbor = natn[global][h];
      GridPair pair = {atom, h, 0, 0};
      if (NumOLG[atom][h]==0) continue;
      /* The transport density drops images along the first lattice vector,
         so both blocks of a pair that crosses it need their own points. */
      if (h && G2ID[neighbor]==rank && density_image(ncn[global][h])){
        const int other = F_G2M[neighbor], reverse = RMI1[atom][h][0];
        if (reverse>0 && (other!=atom || reverse!=h) && RMI1[other][reverse][0]==h &&
            NumOLG[other][reverse]==NumOLG[atom][h]){
          /* Alternate between the atoms to share the visits evenly. */
          int visited = other==atom ? h<reverse : (atom+other)%2 ? atom<other : atom>other;
          if (!visited) continue;
          pair.other = other;
          pair.reverse = reverse;
        }
      }
      *next++ = pair;
    }
  }
  *count = next-pairs;
  return pairs;
}

double *grid_workspace(size_t values)
{
  return Aligned_Buffer(values<GridBlockValues ? GridBlockValues : values);
}

OPENMX_AVX2
static void widen_rows(double *dest, GridOrbitals source, int first, int count)
{
  const int orbitals = source.count;
  for (int p=first; p<first+count; p++, dest+=orbitals){
    const Type_Orbs_Grid *row = grid_row(source, p);
    for (int i=0; i<orbitals; i++) dest[i] = row[i];
  }
}

void pack_orbitals(double *dest, GridOrbitals source, int first, int count)
{
  widen_rows(dest, source, first, count);
}

void integrate_rows(double *sum, int functions, PackRows pack, const void *source,
                    GridOrbitals right, int points, double *work)
{
  const int block = grid_block_points(functions+right.count);
  double *packed = work+(size_t)block*functions, one = 1.0;
  memset(sum, 0, sizeof(*sum)*functions*right.count);
  for (int first=0; first<points; first+=block){
    int count = grid_block_size(first, points, block);
    pack(work, source, first, count);
    pack_orbitals(packed, right, first, count);
    F77_NAME(dgemm,DGEMM)("N","T",&right.count,&functions,&count,&GridVol,packed,&right.count,
                          work,&functions,&one,sum,&right.count);
  }
}

void multiply_orbitals(double *result, double *matrix, int width,
                       GridOrbitals source, int first, int count, double *packed)
{
  double one = 1.0, zero = 0.0;
  pack_orbitals(packed, source, first, count);
  F77_NAME(dgemm,DGEMM)("N","N",&width,&count,&source.count,&one,matrix,&width,
                        packed,&source.count,&zero,result,&width);
}
