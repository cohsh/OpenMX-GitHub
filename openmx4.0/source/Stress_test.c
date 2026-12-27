/**********************************************************************
  Stress_test.c:

     Stress_test.c is a subroutine to check consistency between 
     analytic and numerical stress tensor.

  Log of Stress_test.c:

     15/July/2015  Released by T.Ozaki

***********************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "openmx_common.h"
#include "openmx_run.h"
#include "md_cell.h"

/* The nine strain components are ordered by row. Apply each sign
   to the original lattice with the same fractional coordinates. */
static void strain_cell(int pq, int side, double step, const void *reference)
{
  const double (*original)[4] = reference;
  double strain[4][4] = {{0}};
  for (int i=1; i<=3; i++) strain[i][i] = 1.0;
  /* Lattice vectors are rows, so multiply by the transposed strain. */
  strain[1+pq%3][1+pq/3] += side ? step : -step;
  MD_CellProduct(original, strain, tv);
  for (int atom=1; atom<=atomnum; atom++)
    Cell_Cartesian(Cell_Gxyz[atom], Grid_Origin, Gxyz[atom]+1);
}

int Check_Stress(char *argv[])
{
  double original[4][4], analytic[9];
  if (!OpenMX_ConsistencyStep(1, 1)) return EXIT_FAILURE;
  for (int pq=0; pq<9; pq++) analytic[pq] = Stress_Tensor[pq];
  for (int i=1; i<=3; i++)
    for (int j=1; j<=3; j++) original[i][j] = tv[i][j];

  return OpenMX_Differences(argv[1], 1, 0.0001, analytic, original, strain_cell);
}
