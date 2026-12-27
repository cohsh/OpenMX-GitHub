/**********************************************************************
  DIIS_Mixing_Rhok.c:

     DIIS_Mixing_Rhok.c is a subroutine to achieve self-consistent field
     using the direct inversion in the iterative subspace in k-space.

  Log of DIIS_Mixing_Rhok.c:

     3/Jan/2005  Released by T.Ozaki

***********************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "mpi.h"
#include "openmx_common.h"
#include "mixing_grid.h"

#include <limits.h>
#include "lapack_prototypes.h"
#include "pulay.h"

/* Histories start at column one. Column zero is scratch space and must
   never enter either the dot products or the collective. */
double Grid_Pulay(int iteration, int *count,
                  double **real_part, double **imag_part, double *coeff)
{
  int m = iteration-1 < Num_Mixing_pDM ? iteration-1 : Num_Mixing_pDM;
  int k = My_NumGridB_CB;
  double *gram = NULL, **rows = NULL, one = 1.0;
  if (m>0 && m<=INT_MAX/m){
    gram = calloc((size_t)m*m, sizeof(*gram));
    rows = malloc((size_t)m*sizeof(*rows));
  }
  if (!gram || !rows){
    fprintf(stderr, "Cannot allocate the reciprocal-space residual matrix.\n");
    MPI_Abort(mpi_comm_level1, EXIT_FAILURE);
    exit(EXIT_FAILURE);
  }
  *count = m;
  for (int s=0; k>0 && s<Mixing_Grid_Channels(); s++){
    double *parts[] = {real_part[s]+k, imag_part[s]+k};
    for (int i=0; i<2; i++){
      F77_NAME(dsyrk,DSYRK)("U", "T", &m, &k, &one, parts[i], &k, &one, gram, &m);
    }
  }
  /* The upper triangle in Fortran storage is the lower triangle here.
     Pack forwards and unpack backwards to reuse the same storage. */
  int pos = 0;
  for (int i=0; i<m; i++){
    rows[i] = gram + (size_t)i*m;
    for (int j=0; j<=i; j++) gram[pos++] = rows[i][j];
  }
  MPI_Allreduce(MPI_IN_PLACE, gram, pos, MPI_DOUBLE, MPI_SUM, mpi_comm_level1);
  for (int i=m-1; i>=0; i--)
    for (int j=i; j>=0; j--) rows[i][j] = gram[--pos];
  for (int i=0; i<m; i++)
    for (int j=0; j<i; j++) rows[j][i] = rows[i][j];
  double norm = gram[0];
  Pulay_Coefficients(m, rows, coeff, PULAY_STANDARD);
  free(rows);
  free(gram);
  return norm;
}
