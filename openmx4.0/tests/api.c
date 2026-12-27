/* Exercise the public C entry point with a caller-owned communicator. */
#include <stdio.h>
#include <stdlib.h>
#include "../source/openmx_api.h"

int main(int argc, char **argv)
{
  int finalized, status;
  MPI_Comm comm;
  MPI_Init(&argc, &argv);
  MPI_Comm_dup(MPI_COMM_WORLD, &comm);
  if (argc!=2 || openmx_api(comm, NULL, 1)==0 || openmx_api(comm, argv[1], 0)==0){
    MPI_Abort(comm, EXIT_FAILURE);
    return EXIT_FAILURE;
  }
  status = openmx_api(comm, argv[1], 1);
  MPI_Finalized(&finalized);
  if (finalized) return EXIT_FAILURE;
  MPI_Comm_free(&comm);
  MPI_Finalize();
  return status;
}
