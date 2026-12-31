/* Products of orbitals on the real space grid with blocks of matrices. */
#include <stdio.h>
#include <stdlib.h>
#include "openmx_common.h"
#include "mpi.h"
#include "lapack_prototypes.h"
#include "cpu_dispatch.h"
#include "grid_orbitals.h"

double *grid_workspace(size_t values)
{
  const size_t line = 64/sizeof(double);
  size_t lines = ((values<GridBlockValues ? GridBlockValues : values)+line-1)/line;
  void *work = NULL;
  /* The alignment of the operands can change the rounding of a library product. */
  if (posix_memalign(&work, 64, sizeof(double)*line*lines)){
    fprintf(stderr, "Cannot allocate the orbital workspace.\n");
    MPI_Abort(mpi_comm_level1, EXIT_FAILURE);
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
