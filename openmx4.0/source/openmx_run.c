/* Shared OpenMX calculation driver for command-line, library and test runs. */

#include <stdio.h>
#include <stdlib.h>
#include <omp.h>
#include "openmx_common.h"
#include "openmx_run.h"
#include "tran_prototypes.h"
#include "tran_variables.h"

void OpenMX_UseCommunicator(MPI_Comm comm)
{
  mpi_comm_level1 = MPI_COMM_WORLD1 = comm;
  MPI_Comm_size(comm, &NUMPROCS_MPI_COMM_WORLD);
  MPI_Comm_rank(comm, &MYID_MPI_COMM_WORLD);
  Num_Procs = NUMPROCS_MPI_COMM_WORLD;
  Runtest_flag = ML_flag = ForceConsistency_flag = StressConsistency_flag = 0;
}

int OpenMX_SetThreads(int count)
{
  int invalid = count <= 0;
  MPI_Allreduce(MPI_IN_PLACE, &invalid, 1, MPI_INT, MPI_MAX, mpi_comm_level1);
  if (invalid) return EXIT_FAILURE;
  openmp_threads_num = count;
  omp_set_num_threads(count);
  return EXIT_SUCCESS;
}

void OpenMX_PrintBanner(void)
{
  if (MYID_MPI_COMM_WORLD==Host_ID){
    printf("\n*******************************************************\n");
    printf("*******************************************************\n");
    printf(" Welcome to OpenMX   Ver. %s                           \n",Version_OpenMX);
    printf(" Copyright (C), 2002-2026, T. Ozaki                    \n");
    printf(" OpenMX comes with ABSOLUTELY NO WARRANTY.             \n");
    printf(" This is free software, and you are welcome to         \n");
    printf(" redistribute it under the constitution of the GNU-GPL.\n");
    printf("*******************************************************\n");
    printf("*******************************************************\n\n");
  }
}

static void calculate(int argc, char *argv[], int myid)
{
  int MD_iter = 1;

  do {

    /* for DFT-D2 by okuno and DFT-D3 by Ellner, and modified by Ozaki */
    if (dftD_switch==1 && version_dftD==2) DFTDvdW_init(MD_iter);   /* DFT-D2 */
    if (dftD_switch==1 && version_dftD==3) DFTD3vdW_init(MD_iter);  /* DFT-D3 */

    /* EvsLC and cell optimization rebuild the grid for each cell. */
    int rebuild = MD_switch==12 || MD_cellopt_flag==1;
    CompTime[myid][2] += truncation(rebuild ? 1 : MD_iter, 1);

    if (ML_flag==1 && myid==Host_ID) Get_VSZ(MD_iter);

    if (Solver==4) {
      TRAN_Calc_GridBound( mpi_comm_level1, atomnum, WhatSpecies, Spe_Atom_Cut1,
                           Ngrid1, Grid_Origin, Gxyz, tv, gtv, rgtv, Left_tv, Right_tv );

      /* output: TRAN_region[], TRAN_grid_bound */
    }

    if (Solver!=4 || TRAN_SCF_skip==0){

      CompTime[myid][3] += DFT(MD_iter,(MD_iter-1)%orbitalOpt_per_MDIter+1);
      iterout(MD_iter+MD_Current_Iter,MD_TimeStep*(MD_iter+MD_Current_Iter-1),filepath,filename);

      /* MD or geometry optimization */

      if (ML_flag==0) CompTime[myid][4] += MD_pac(MD_iter,argv[1]);
    }
    else{
      MD_Opt_OK = 1;
    }

    MD_iter++;

  } while(MD_Opt_OK==0 && (MD_iter+MD_Current_Iter)<=MD_IterNumber);

  if ( TRAN_output_hks ) {
     /* left is dummy */
     TRAN_RestartFile(mpi_comm_level1, "write","left",filepath,TRAN_hksoutfilename);
  }

  /****************************************************
               calculate Voronoi charge
  ****************************************************/

  if (Voronoi_Charge_flag==1) Voronoi_Charge();

  /****************************************************
        calculate Voronoi orbital magnetic moment
  ****************************************************/

  if (Voronoi_OrbM_flag==1) Voronoi_Orbital_Moment();

  /****************************************************
        output analysis of decomposed energies
  ****************************************************/

  if (Energy_Decomposition_flag==1) Output_Energy_Decomposition();

  /****************************************************
  making of a file *.frac for the fractional coordinates
  ****************************************************/

  Make_FracCoord(argv[1]);

  /****************************************************
   generate Wannier functions added by Hongming Weng
  ****************************************************/

  /* hmweng */
  if(Wannier_Func_Calc){
    if (myid==Host_ID) printf("Calling Generate_Wannier...\n");
    fflush(0);

    Generate_Wannier(argv[1]);
  }

  /****************************************************
      population analysis based on atomic orbitals
              resembling Wannier functions
  ****************************************************/

  if(pop_anal_aow_flag){
    if (myid==Host_ID) printf("Population analysis based on atomic orbitals resembling Wannier functions\n");
    fflush(0);

    Population_Analysis_Wannier2(argv);
  }

  /*********************************************************
     Electronic transport calculations based on NEGF:
     transmission, current, eigen channel analysis, and
     real space analysis of current
  *********************************************************/

  if (Solver==4 && TRAN_analysis==1) {

    /* if SCF is skipped, calculate values of basis functions on each grid */
    if (1<=TRAN_SCF_skip) Set_Orbitals_Grid(0);

    if (SpinP_switch==3) {
      TRAN_Main_Analysis_NC( mpi_comm_level1, argc, argv, Matomnum, M2G,
                             GridN_Atom, GridListAtom, CellListAtom,
                             Orbs_Grid, TNumGrid );
    }
    else {
      TRAN_Main_Analysis( mpi_comm_level1, argc, argv, Matomnum, M2G,
                          GridN_Atom, GridListAtom, CellListAtom,
                          Orbs_Grid, TNumGrid );
    }
  }
}

int OpenMX_Run(int argc, char *argv[], double start)
{
  return OpenMX_RunCase(argc, argv, start, NULL);
}

int OpenMX_RunCase(int argc, char *argv[], double start, struct OpenMX_TestFiles *files)
{
  int i, ready = 1;
  const int numprocs = NUMPROCS_MPI_COMM_WORLD;
  const int myid = MYID_MPI_COMM_WORLD;
  const int diagnostic = ForceConsistency_flag || StressConsistency_flag;
  double end;
  static char fileMemory[2*YOUSO10 + 32];

  /* NEB uses its own image communicators and iteration loop. */
  Runtest_flag = files!=NULL;
  if (!Runtest_flag && neb_check(argv)) neb(argc,argv);

  CompTime = malloc(sizeof(*CompTime)*numprocs);
  for (i=0; i<numprocs; i++){
    CompTime[i] = calloc(30, sizeof(**CompTime));
  }
  OpenMX_PrintBanner();

  Init_List_YOUSO();
  remake_headfile = 0;
  ScaleSize = 1.2;

  /****************************************************
                   Read the input file
  ****************************************************/

  init_alloc_first();

  CompTime[myid][1] = readfile(argv);
  MPI_Barrier(MPI_COMM_WORLD1);

  /* Use the paths resolved by Input_std, before opening any result files. */
  if (files){
    if (myid==Host_ID) ready = OpenMX_PrepareTest(files);
    MPI_Bcast(&ready, 1, MPI_INT, Host_ID, mpi_comm_level1);
    if (!ready) goto release_times;
  }

  /* initialize PrintMemory routine */

  sprintf(fileMemory,"%s%s.memory%i",filepath,filename,myid);
  PrintMemory(fileMemory,0,"init");
  PrintMemory_Fix();

  /* initialize */

  init();

  if (ForceConsistency_flag) Check_Force(argv);
  else if (StressConsistency_flag) Check_Stress(argv);
  else calculate(argc, argv, myid);

  CompTime[myid][20] = OutData(argv[1]);
  if (!diagnostic){
    if (HS_fileout==1) SCF2File("write",argv[1]);
    dtime(&end);
    CompTime[myid][0] = end - start;
    Output_CompTime();
  }

release_times:
  for (i=0; i<numprocs; i++) free(CompTime[i]);
  free(CompTime);
  CompTime = NULL;
  if (!ready) return EXIT_FAILURE;

  Merge_LogFile(argv[1]);
  if (!diagnostic && Solver==4){
    TRAN_Deallocate_Atoms();
    TRAN_Deallocate_RestartFile("left");
    TRAN_Deallocate_RestartFile("right");
  }
  Free_Arrays(0);
  if (diagnostic) return EXIT_SUCCESS;

  PrintMemory("total",0,"sum");
  MPI_Barrier(MPI_COMM_WORLD1);
  if (myid==Host_ID){
    printf("\nThe calculation was normally finished.\n");
    fflush(stdout);
  }
  return EXIT_SUCCESS;
}
