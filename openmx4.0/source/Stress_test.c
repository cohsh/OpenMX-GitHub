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

void Check_Stress(char *argv[])
{
  const double step = 0.0001;
  double original[4][4], analytic[9], numerical[9];
  OpenMX_SetForceTerms(stress_flag);

  truncation(1, 1);
  DFT(1, 0);
  for (int pq=0; pq<9; pq++) analytic[pq] = Stress_Tensor[pq];
  for (int i=1; i<=3; i++)
    for (int j=1; j<=3; j++) original[i][j] = tv[i][j];

  /* The nine strain components are ordered by row. Apply each sign
     to the original lattice with the same fractional coordinates. */
  for (int pq=0; pq<9; pq++){
    double energy[2];
    for (int side=0; side<2; side++){
      Scf_RestartFromFile = 0;
      double strain[4][4] = {{0}};
      for (int i=1; i<=3; i++) strain[i][i] = 1.0;
      strain[1+pq/3][1+pq%3] += side ? step : -step;
      for (int i=1; i<=3; i++)
        for (int j=1; j<=3; j++)
          tv[j][i] = Dot_Product(strain[i], original[j]);

      for (int atom=1; atom<=atomnum; atom++)
        Cell_Cartesian(Cell_Gxyz[atom], Grid_Origin, Gxyz[atom]+1);
      truncation(2+side, 1);
      DFT(2+side, 0);
      energy[side] = Utot;
    }
    numerical[pq] = 0.5*(energy[1]-energy[0])/step;
  }

  OpenMX_WriteConsistency(1, argv[1], step, analytic, numerical);
}
