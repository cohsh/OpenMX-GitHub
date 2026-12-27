/*****************************************************************************

  Ver. 4.0 (26/April/2026)

  OpenMX (Open source package for Material eXplorer) is a program package
  for linear scaling density functional calculations of large-scale materials.
  Almost time-consuming parts can be performed in O(N) operations where N is
  the number of atoms (or basis orbitals). Thus, the program might be useful
  for studies of large-scale materials.
  The distribution of this program package follows the practice of
  the GNU General Public Licence (GPL).

  OpenMX is based on 

   *  Local density and generalized gradient approximation (LDA, LSDA, GGA)
      to the exchange-corellation term
   *  Norm-conserving pseudo potentials
   *  Variationally optimized pseudo atomic basis orbitals
   *  Solution of Poisson's equation using FFT
   *  Evaluation of two-center integrals using Fourier transformation
   *  Evaluation of three-center integrals using fixed real space grids
   *  Simple mixing, direct inversion in the interative subspace (DIIS),
      and Guaranteed-reduction Pulay's methods for SCF calculations.
   *  Solution of the eigenvalue problem using O(N) methods
   *  ...

  See also our website (http://www.openmx-square.org/)
  for recent developments.


    **************************************************************
     Copyright

     Taisuke Ozaki

     Present (15/April/2026) official address

       Institute for Solid State Physics, University of Tokyo,
       Kashiwanoha 5-1-5, Kashiwa, Chiba 277-8581, Japan

       e-mail: t-ozaki@issp.u-tokyo.ac.jp
    **************************************************************
 
*****************************************************************************/

/**********************************************************************
  openmx.c:

     openmx.c is the main routine of OpenMX.

  Log of openmx.c:

     5/Oct/2003  Released by T.Ozaki

***********************************************************************/

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "openmx_common.h"
#include "openmx_run.h"

/* Retain the last occurrence of each command-line option. */
static int option_index(int argc, char *argv[], const char *name)
{
  int index = -1;
  if (MYID_MPI_COMM_WORLD==Host_ID){
    for (int i=1; i<argc; i++){
      if (strcmp(argv[i],name)==0) index = i;
    }
  }
  MPI_Bcast(&index, 1, MPI_INT, Host_ID, MPI_COMM_WORLD1);
  return index;
}

static int thread_count(const char *value)
{
  char *end;
  if (!value || *value<'0' || *value>'9') return 0;
  errno = 0;
  long count = strtol(value, &end, 10);
  return errno || *end || count>INT_MAX ? 0 : (int)count;
}

int main(int argc, char *argv[])
{
  int myid, nt, force, stress, status;
  double start;

  MPI_Init(&argc,&argv);
  OpenMX_UseCommunicator(MPI_COMM_WORLD);
  myid = MYID_MPI_COMM_WORLD;
#ifdef LEAK_DETECT
  leak_detect_init();
#endif
  dtime(&start);

  if (argc==1){
    if (myid==Host_ID) printf("\nCould not find an input file.\n\n");
    MPI_Finalize();
    return EXIT_FAILURE;
  }
  nt = option_index(argc, argv, "-nt");
  const int threads = nt<0 ? 1 : thread_count(nt+1<argc ? argv[nt+1] : NULL);
  if (OpenMX_SetThreads(threads)){
    if (myid==Host_ID) fprintf(stderr, "Expected a positive thread count after -nt.\n");
    MPI_Finalize();
    return EXIT_FAILURE;
  }
  if (myid==Host_ID){
    printf("\nThe number of threads in each node for OpenMP parallelization is %d.\n\n",openmp_threads_num);
  }

  /****************************************************
    ./openmx -show directory

    showing PAOs and VPS used in input files stored in
    "directory".
  ****************************************************/

  if (strcmp(argv[1],"-show")==0){
    Show_DFT_DATA(argv);
    exit(0);
  }

  status = OpenMX_TestCommand(argc, argv);
  if (status!=0){
    MPI_Finalize();
    return status>0 ? EXIT_SUCCESS : EXIT_FAILURE;
  }

  if ((argc==2 || argc==3) && strcmp(argv[1], "-mltest")==0){
    Memory_Leak_test(argc,argv);
    MPI_Finalize();
    return EXIT_SUCCESS;
  }

  if ((argc==3 || argc==4) &&
      (strcmp(argv[1], "-forcetest")==0 || strcmp(argv[1], "-stresstest")==0)){
    if (strlen(argv[2])!=1 || argv[2][0]<'0' || argv[2][0]>'8'){
      if (myid==Host_ID) fprintf(stderr, "Unsupported flag for %s.\n", argv[1]);
      MPI_Finalize();
      return EXIT_FAILURE;
    }
    if (strcmp(argv[1], "-forcetest")==0){
      force_flag = argv[2][0] - '0';
      Force_test(argc,argv);
    }
    else {
      stress_flag = argv[2][0] - '0';
      Stress_test(argc,argv);
    }
    MPI_Finalize();
    return EXIT_SUCCESS;
  }

  ML_flag = option_index(argc, argv, "-mltest2") >= 0;
  force = option_index(argc, argv, "-forcetest2");
  stress = option_index(argc, argv, "-stresstest2");
  if (force+1>=argc || stress+1>=argc){
    if (myid==Host_ID) fprintf(stderr, "Missing consistency test flag.\n");
    MPI_Finalize();
    return EXIT_FAILURE;
  }
  if (force>=0){
    force_flag = atoi(argv[force+1]);
    ForceConsistency_flag = 1;
  }
  else if (stress>=0){
    stress_flag = atoi(argv[stress+1]);
    StressConsistency_flag = 1;
  }

  status = OpenMX_Run(argc, argv, start);
#ifdef LEAK_DETECT
  leak_detect_check();
  leak_detect_finalize();
#endif
  MPI_Finalize();
  return status;
}
