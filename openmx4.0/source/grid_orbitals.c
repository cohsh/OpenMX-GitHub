/* Products of orbitals on the real space grid with blocks of matrices. */
#include <stdio.h>
#include <stdlib.h>
#include "openmx_common.h"
#include "lapack_prototypes.h"
#include "force_density.h"
#include "cpu_dispatch.h"
#include "atom_grid.h"
#include "grid_orbitals.h"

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
  const size_t line = 64/sizeof(double);
  size_t lines = ((values<GridBlockValues ? GridBlockValues : values)+line-1)/line;
  void *work = NULL;
  /* The alignment of the operands can change the rounding of a library product. */
  if (posix_memalign(&work, 64, sizeof(double)*line*lines)){
    fprintf(stderr, "Cannot allocate the orbital workspace.\n");
    abort();
  }
  return work;
}

OPENMX_AVX2
static void widen_rows(double *dest, GridOrbitals source, int first, int count)
{
  const int orbitals = source.count;
  for (int p=first; p<first+count; p++, dest+=orbitals){
    const int point = source.indices ? source.indices[p] : p;
    if (source.contracted){
      for (int i=0; i<orbitals; i++) dest[i] = source.values[i][point];
    }
    else {
      const Type_Orbs_Grid *row = source.values[point];
      for (int i=0; i<orbitals; i++) dest[i] = row[i];
    }
  }
}

void pack_orbitals(double *dest, GridOrbitals source, int first, int count)
{
  widen_rows(dest, source, first, count);
}

void multiply_orbitals(double *result, double *matrix, int width,
                       GridOrbitals source, int first, int count, double *packed)
{
  double one = 1.0, zero = 0.0;
  pack_orbitals(packed, source, first, count);
  F77_NAME(dgemm,DGEMM)("N","N",&width,&count,&source.count,&one,matrix,&width,
                        packed,&source.count,&zero,result,&width);
}
