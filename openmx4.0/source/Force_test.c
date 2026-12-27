/**********************************************************************
  Force_test.c:

     Force_test.c is a subroutine to check consistency between 
     analytic and numerical forces

  Log of Force_test.c:

     20/Oct/2005  Released by T.Ozaki

***********************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "openmx_common.h"
#include "openmx_run.h"

static void displace(int axis, int side, double step, const void *reference)
{
  const double *position = reference;
  if (!side){
    for (int d=1; d<=3; d++) Gxyz[1][d] = position[d];
    Gxyz[1][axis+1] -= step;
  }
  else Gxyz[1][axis+1] += 2.0*step;
}

int Check_Force(char *argv[])
{
  double position[4], analytic[3];
  for (int d=1; d<=3; d++) position[d] = Gxyz[1][d];

  /* The undisplaced geometry is common to the three Cartesian directions. */
  if (!OpenMX_ConsistencyStep(1, 0)) return EXIT_FAILURE;
  if (MYID_MPI_COMM_WORLD==G2ID[1])
    for (int d=0; d<3; d++) analytic[d] = -Gxyz[1][17+d];
  MPI_Bcast(analytic, 3, MPI_DOUBLE, G2ID[1], mpi_comm_level1);

  return OpenMX_Differences(argv[1], 0, 0.0003, analytic, position, displace);
}
