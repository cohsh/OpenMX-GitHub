/**********************************************************************
  openmx_api.c:

    openmx_api.c is an API routine which is called from an external program.

 Log of openmx_api.c:

    15/April/2026  Released by T. Ozaki

***********************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "openmx_common.h"
#include "openmx_api.h"
#include "openmx_run.h"

int openmx_api(MPI_Comm mpi_commWD, const char *omp_input_file, int OMP_threadN)
{
  char path[YOUSO10];
  char *argv[] = {"openmx_api", path, NULL};
  double start;
  size_t length = omp_input_file ? strlen(omp_input_file) : 0;
  int invalid = length == 0 || length >= sizeof(path);

  MPI_Allreduce(MPI_IN_PLACE, &invalid, 1, MPI_INT, MPI_MAX, mpi_commWD);
  if (invalid) return EXIT_FAILURE;
  memcpy(path, omp_input_file, length + 1);

  OpenMX_UseCommunicator(mpi_commWD);
  if (OpenMX_SetThreads(OMP_threadN)) return EXIT_FAILURE;
  dtime(&start);
  return OpenMX_Run(2, argv, start);
}

int openmx_api_f(MPI_Fint fcomm, const char *omp_input_file, int OMP_threadN)
{
  MPI_Comm ccomm;
  ccomm = MPI_Comm_f2c(fcomm);
  return openmx_api(ccomm, omp_input_file, OMP_threadN);
}
