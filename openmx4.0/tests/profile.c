/* Exercise the production timing reductions on a reordered communicator.
   Run in a fresh directory and use check_profile.py to inspect both tables. */
#define _POSIX_C_SOURCE 200809L
#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "../source/openmx_common.h"
#include "../source/openmx_profile.h"

int main(int argc, char **argv)
{
  int world, rank, size;
  MPI_Init(&argc, &argv);
  MPI_Comm_rank(MPI_COMM_WORLD, &world);
  MPI_Comm_split(MPI_COMM_WORLD, 0, -world, &mpi_comm_level1);
  MPI_Comm_rank(mpi_comm_level1, &rank);
  MPI_Comm_size(mpi_comm_level1, &size);
  MYID_MPI_COMM_WORLD = rank;
  if (rank==Host_ID && mkdir("timing-test", 0700)) MPI_Abort(mpi_comm_level1, 1);
  strcpy(filepath, "timing-test/");
  level_stdout = 0;
  scf_stress_flag = 1;

  for (int pass=0; pass<2; pass++){
    /* Only the local root selects the mode. The second case disables it. */
    if (setenv("OPENMX_PROFILE", (rank==Host_ID)==(pass==0) ? "1" : "0", 1))
      MPI_Abort(mpi_comm_level1, 2);
    OpenMX_ResetTimes(1);
    for (int i=0; i<OPENMX_TIME_COUNT; i++){
      if (CompTime[i]!=0.0) MPI_Abort(mpi_comm_level1, 3);
    }
    strcpy(filename, pass ? "ordinary" : "detailed");
    CompTime[0] = 20.0 + size + rank;
    CompTime[3] = 10.0 + size + rank;
    /* Opposing rank order makes a difference of global maxima incorrect. */
    double stages[OPENMX_TIME_COUNT] = {[7] = rank, [9] = size-rank, [22] = 0.5};
    OpenMX_RecordDFT(1, CompTime[3], stages);
    OpenMX_ProfileCache(1024*(rank+1));
    OpenMX_ProfileCache(128);
    for (int i=0; i<rank; i++){
      double start = OpenMX_StartTimer(0);
      OpenMX_StopTimer(PROFILE_ASSEMBLE, start, 0);
    }
    Output_CompTime();
  }
  MPI_Comm_free(&mpi_comm_level1);
  MPI_Finalize();
  return 0;
}
