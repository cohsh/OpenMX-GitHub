/**********************************************************************
  Band_DFT_Col.c:

     Band_DFT_Col.c is a subroutine to perform band calculations
     based on a collinear DFT

  Log of Band_DFT_Col.c:

     22/Nov/2001  Released by T. Ozaki

***********************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include "mpi.h"
#include "openmx_common.h"
#include "lapack_prototypes.h"
#include "band_solver.h"
#include "tran_variables.h"
#include <omp.h>

#define  measure_time  0

void Calculate_ParDM_AK1( int myworld1, int myworld2, int numprocs0,
			  int myid0, int myid1, int myid2, int size_H1,
			  int spin, int kloop, double ChemP, 
			  int *T_k_op, 
			  double *T_KGrids1, double *T_KGrids2, double *T_KGrids3, 
			  double *H1, int *is2, int *ie2, int *MP,
			  double ***EIGEN, dcomplex **EVec1, double *CDM1,
			  double **ReEVec0, double **ImEVec0, 
			  double **ReEVec1, double **ImEVec1,
			  MPI_Comm *MPI_CommWD1, int *Comm_World_StartID1 );

void Calculate_ParDM_NonAK1(int spin, int kloop, int MaxN, int *MP,
			    int *T_k_op, 
			    double *T_KGrids1, double *T_KGrids2, double *T_KGrids3, 
		  	    double ***EIGEN, dcomplex **EVec1, double *ParDM1,
			    double **ReEVec0, double **ImEVec0, 
			    double **ReEVec1, double **ImEVec1);




/* Matrix values and their sparse traversal order for one spin channel. */
typedef struct {
  int *offset, *atoms, *counts, *starts, *first_atom;
  double *h, *s;
  dcomplex *hamiltonian, *work, *transform;
  double *energies, *overlap_values;
  int n, states;
  BandGrid *grid;
} CollinearBand;

static int gather_spin(CollinearBand *band, double *****nh, int spin,
                       int both, double *scratch)
{
  int size = 0;
  /* All ranks gather the same spin blocks in the same order. */
  for (int s=0; s<=(both ? 1 : 0); s++){
    size = Get_OneD_HS_Col(1, nh[both ? s : spin], s ? scratch : band->h,
                           band->offset, band->atoms, band->counts, band->starts,
                           band->first_atom);
  }
  if (both && spin) memcpy(band->h, scratch, (size_t)size*sizeof(double));
  return size;
}

/* Both the initial pass and any memory-limited replay use this solver. */
static void solve_point(CollinearBand *band, double k1, double k2, double k3,
                        int build_s, dcomplex *saved_s,
                        double *s_time, double *product_time, double *h_time)
{
  int n = band->n;
  dcomplex *h = band->hamiltonian, *c = band->work;
  dcomplex *s = saved_s ? saved_s : band->transform;
  double *values = band->energies;
  double start, end;
  BandBlock blocks[] = {{band->h, h, 0}, {band->s, c, 0}};
  band_build(band->offset, band->atoms, k1, k2, k3, blocks, build_s ? 2 : 1);
  if (build_s){
    if (measure_time) dtime(&start);
    band_solve_complex(band->grid, BAND_OVERLAP, n, n, c, values+1, s);
    if (measure_time){
      dtime(&end);
      *s_time += end-start;
    }
    band_overlap_basis(n, s, values, band->overlap_values, BAND_COLLINEAR);
  }

  if (measure_time) dtime(&start);
  band_transform_block(n, s, h, c);
  if (measure_time){
    dtime(&end);
    *product_time += end-start;
    start = end;
  }
  band_solve_complex(band->grid, BAND_HAMILTONIAN, n, band->states, h, values+1, c);
  if (measure_time){
    dtime(&end);
    *h_time += end-start;
  }
}

static void back_transform(CollinearBand *band, dcomplex *saved_s)
{
  band_back_transform(band->n, band->states, band->work,
                      saved_s ? saved_s : band->transform,
                      band->hamiltonian, descC, descS, descH);
}

double Band_DFT_Col(struct BandCache *cache,
                    int SCF_iter,
                    int knum_i, int knum_j, int knum_k,
		    int SpinP_switch,
                    int ParDM_flag, 
		    double *****nh,
		    double *****ImNL,
		    double ****CntOLP,
		    double *****CDM,
		    double *****EDM,
		    double Eele0[2], double Eele1[2], 
		    int *MP,
		    int *order_GA,
		    double *ko,
		    double *koS,
		    double ***EIGEN,
		    double *H1,   
		    double *S1,   
		    double *CDM1,  
		    double *EDM1,
		    dcomplex **EVec1,
		    dcomplex *Ss,
		    dcomplex *Cs,
                    dcomplex *Hs,
		    int ***k_op,
		    int *T_k_op,
		    int **T_k_ID,
		    double *T_KGrids1,
		    double *T_KGrids2,
		    double *T_KGrids3,
                    int myworld1,
		    int *NPROCS_ID1,
		    int *Comm_World1,
		    int *NPROCS_WD1,
		    int *Comm_World_StartID1,
		    MPI_Comm *MPI_CommWD1,
                    int myworld2,
		    int *NPROCS_ID2,
		    int *NPROCS_WD2,
		    int *Comm_World2,
		    int *Comm_World_StartID2,
		    MPI_Comm *MPI_CommWD2)
{
  static int firsttime=1;
  BandGrid grid;
  int n, MaxN;
  int i,j,k,l,p;
  int i1,j1,kmin,kmax,po,spin;
  int l1,l2,l3,loop_num;
  int wanA,tnoA,wanB,tnoB;
  int MA_AN,GA_AN,Anum,num_kloop0;
  int T_knum,S_knum,kloop,kloop0;
  double lumos;
  double time0;
  int LB_AN,GB_AN,Bnum;
  double k1,k2,k3;
  double sum,sum_weights;
  double Num_State;
  double FermiF,tmp1;
  double eig,kw;
  double x,Dnum,ChemP_MAX,ChemP_MIN;
  int *is2,*ie2;
  int *My_NZeros;
  int *SP_NZeros;
  int *SP_Atoms;

  int all_knum; 
  double d1,d2,d3,d4,ReA,ImA;
  double My_Eele1[2]; 
  double TZ,dum,kRn,si,co;
  double TStime,TEtime,SiloopTime,EiloopTime;
  double Stime,Etime,Stime0,Etime0;
  double Stime1,Etime1;
  double FermiEps=1.0e-13;
  double x_cut=60.0;

  char file_EV[YOUSO10];
  FILE *fp_EV;
  char buf[fp_bsize];          /* setvbuf */
  int Rn,size_H1;
  int numprocs0,myid0;
  int ID;
  int myid1;
  int numprocs2,myid2;

  int tag=999,IDS,IDR;
  MPI_Status stat;
  MPI_Request request;

  double time1,time2,time3;
  double time4,time5,time6;
  double time7,time8,time9;
  double time10,time11,time12;
  double time81,time82,time83;
  double time84,time85;
  double time51,time11A,time11B;

  double *TmpEIGEN,**ReEVec0,**ImEVec0,**ReEVec1,**ImEVec1;
  double *ParDM1;

  /* for time */
  dtime(&TStime);

  time1 = 0.0;
  time2 = 0.0;
  time3 = 0.0;
  time4 = 0.0;
  time5 = 0.0;
  time6 = 0.0;
  time7 = 0.0;
  time8 = 0.0;
  time9 = 0.0;
  time10 = 0.0;
  time11 = 0.0;
  time12 = 0.0;
  time81 = 0.0;
  time82 = 0.0;
  time83 = 0.0;
  time84 = 0.0;
  time85 = 0.0;
  time51 = time11A = time11B = 0.0;

  /* MPI */
  MPI_Comm_size(mpi_comm_level1,&numprocs0);
  MPI_Comm_rank(mpi_comm_level1,&myid0);
  MPI_Barrier(mpi_comm_level1);


  /*********************************************** 
       for pallalel calculations in myworld1
  ***********************************************/

  MPI_Comm_rank(MPI_CommWD1[myworld1],&myid1);
  MPI_Comm group = MPI_CommWD2[myworld2];
  MPI_Comm_size(group, &numprocs2);
  MPI_Comm_rank(group, &myid2);

  /****************************************************
   find the number of basis functions, n
  ****************************************************/

  n = 0;
  TZ = 0.0;
  for (int atom=1; atom<=atomnum; atom++){
    const int species = WhatSpecies[atom];
    n += Spe_Total_CNO[species];
    TZ += Spe_Core_Charge[species];
  }

  /***********************************************
     find the number of states to be solved 
  ***********************************************/

  lumos = 0.4*((double)TZ-(double)system_charge)/2.0;
  if (lumos<50.0) lumos = 100.0;
  MaxN = (TZ-system_charge)/2 + (int)lumos;
  if (n<MaxN) MaxN = n;

  /***********************************************
     allocation of arrays
  ***********************************************/

  My_NZeros = (int*)malloc(sizeof(int)*numprocs0);
  SP_NZeros = (int*)malloc(sizeof(int)*numprocs0);
  SP_Atoms = (int*)malloc(sizeof(int)*numprocs0);

  TmpEIGEN = (double*)malloc(sizeof(double)*(MaxN+1));

  ReEVec0 = (double**)malloc(sizeof(double*)*List_YOUSO[7]);
  for (i=0; i<List_YOUSO[7]; i++){
    ReEVec0[i] = (double*)malloc(sizeof(double)*(MaxN+1));
  }

  ImEVec0 = (double**)malloc(sizeof(double*)*List_YOUSO[7]);
  for (i=0; i<List_YOUSO[7]; i++){
    ImEVec0[i] = (double*)malloc(sizeof(double)*(MaxN+1));
  }

  ReEVec1 = (double**)malloc(sizeof(double*)*List_YOUSO[7]);
  for (i=0; i<List_YOUSO[7]; i++){
    ReEVec1[i] = (double*)malloc(sizeof(double)*(MaxN+1));
  }

  ImEVec1 = (double**)malloc(sizeof(double*)*List_YOUSO[7]);
  for (i=0; i<List_YOUSO[7]; i++){
    ImEVec1[i] = (double*)malloc(sizeof(double)*(MaxN+1));
  }

  if (ParDM_flag==1){
    size_H1 = Get_OneD_HS_Col(0, CntOLP, S1, MP, order_GA, My_NZeros, SP_NZeros, SP_Atoms);
    ParDM1 = (double*)malloc(sizeof(double)*size_H1);
    for (i=0; i<size_H1; i++){ ParDM1[i] = 0.0; }
  }

  double *axes[] = {T_KGrids1, T_KGrids2, T_KGrids3};
  T_knum = band_mesh(BAND_COLLINEAR, knum_i, knum_j, knum_k, k_op, T_k_op, axes, &sum_weights);
  all_knum = band_distribute(T_knum, MPI_CommWD1[myworld1], myworld2,
                                  Comm_World_StartID2, T_k_ID[myworld1],
                                  &S_knum, &num_kloop0);
  if (SpinP_switch==1 && numprocs0==1 && all_knum==1){
    all_knum = 0;
  }

  if (all_knum==1){
    is2 = malloc(sizeof(*is2)*numprocs2);
    ie2 = malloc(sizeof(*ie2)*numprocs2);
    band_partition(MaxN, numprocs2, is2, ie2);
  }

  if (firsttime && memoryusage_fileout) {
    PrintMemory("Band_DFT_Col: My_NZeros", sizeof(int)*numprocs0,NULL);
    PrintMemory("Band_DFT_Col: SP_NZeros", sizeof(int)*numprocs0,NULL);
    PrintMemory("Band_DFT_Col: SP_Atoms", sizeof(int)*numprocs0,NULL);
    if (all_knum==1){
      PrintMemory("Band_DFT_Col: state ranges", 2*sizeof(int)*numprocs2,NULL);
    }
  }

  /****************************************************
     communicate T_k_ID
  ****************************************************/

  if (numprocs0==1 && SpinP_switch==1){
    for (k=0; k<T_knum; k++){
      T_k_ID[1][k] = T_k_ID[0][k];
    }
  }
  else{
    for (spin=0; spin<=SpinP_switch; spin++){
      ID = Comm_World_StartID1[spin];
      MPI_Bcast(&T_k_ID[spin][0], T_knum, MPI_INT, ID, mpi_comm_level1);
    }
  }

  /****************************************************
     store in each processor all the matrix elements
        for overlap and Hamiltonian matrices
  ****************************************************/

  grid = band_grid_open(group, my_prow, my_pcol, na_rows,
                        na_cols, nblk, BAND_COLLINEAR);
  if (measure_time) dtime(&Stime);

  CollinearBand band = {MP, order_GA, My_NZeros, SP_NZeros, SP_Atoms,
                         H1, S1, Hs, Cs, Ss, ko, koS, n, MaxN, &grid};
  const int local_spins = numprocs0==1 ? SpinP_switch+1 : 1;
  const int gather_both = SpinP_switch==1 && numprocs0>1;
  if (all_knum!=1)
    band_prepare(cache, SCF_iter, numprocs2==1 ? n : 0, n, MaxN,
                 local_spins, num_kloop0, mpi_comm_level1);
  else cache = NULL;

  /* Only a fixed basis can reuse a previous iteration's overlap. */
  const int need_s = all_knum==1 ? SCF_iter==1 : !band_has_overlap(cache);
  if (need_s)
    Get_OneD_HS_Col(1, CntOLP, S1, MP, order_GA, My_NZeros, SP_NZeros, SP_Atoms);

  spin = myworld1;
diagonalize1:
  size_H1 = gather_spin(&band, nh, spin, gather_both, CDM1);

  if (measure_time){
    dtime(&Etime);
    time1 += Etime - Stime;
  }

  /****************************************************
                       start kloop
  ****************************************************/

  dtime(&SiloopTime);

  for (kloop0=0; kloop0<num_kloop0; kloop0++){

    kloop = S_knum + kloop0;

    k1 = T_KGrids1[kloop];
    k2 = T_KGrids2[kloop];
    k3 = T_KGrids3[kloop];

    dcomplex *saved_s = band_overlap(cache, kloop0);
    int reuse_spin = saved_s && local_spins==2 && spin==1;
    solve_point(&band, k1, k2, k3, need_s && !reuse_spin, saved_s,
                &time2, &time3, &time4);

    for (l=1; l<=MaxN; l++){
      EIGEN[spin][kloop][l] = ko[l];
    }

    if (3<=level_stdout && 0<=kloop){
      printf(" myid0=%2d spin=%2d kloop %i, k1 k2 k3 %10.6f %10.6f %10.6f\n",
	     myid0,spin,kloop,T_KGrids1[kloop],T_KGrids2[kloop],T_KGrids3[kloop]);
      for (i1=1; i1<=MaxN; i1++){
	if (SpinP_switch==0)
	  printf("  Eigenvalues of Kohn-Sham %2d %15.12f %15.12f\n",
		 i1,EIGEN[0][kloop][i1],EIGEN[0][kloop][i1]);
	else 
	  printf("  Eigenvalues of Kohn-Sham %2d %15.12f %15.12f\n",
		 i1,EIGEN[0][kloop][i1],EIGEN[1][kloop][i1]);
      }
    }

    /* Retain unweighted states until occupations are available. */

    if (measure_time) dtime(&Stime);

    dcomplex *saved = band_vectors(cache, local_spins==1 ? 0 : spin, kloop0);
    if (all_knum==1 || saved) back_transform(&band, saved_s);
    if (saved) band_pack_vectors(saved, Hs, n, MaxN);

    if (all_knum==1){
      band_collect_vectors(&grid, group, n, MaxN, is2, ie2,
                           Hs, EVec1[spin], firsttime);
    } /* if (all_knum==1) */

    if (measure_time){
      dtime(&Etime);
      time5 += Etime - Stime;
    }

  } /* kloop0 */

  if (measure_time) dtime(&EiloopTime);

  if (SpinP_switch==1 && numprocs0==1 && spin==0){
    spin++;  
    goto diagonalize1; 
  }

  /****************************************************
     MPI:

     EIGEN
  ****************************************************/

  if (measure_time){
    MPI_Barrier(mpi_comm_level1);
    dtime(&Stime);
  }

  for (spin=0; spin<=SpinP_switch; spin++){
    for (kloop=0; kloop<T_knum; kloop++){

      /* get ID in the zeroth world */
      ID = Comm_World_StartID1[spin] + T_k_ID[spin][kloop];
      MPI_Bcast(&EIGEN[spin][kloop][0], MaxN+1, MPI_DOUBLE, ID, mpi_comm_level1);
    } 
  }

  if (measure_time){ 
    dtime(&Etime);
    time6 += Etime - Stime;
  }

  /**************************************
         find chemical potential
  **************************************/

  /* for XANES */
  if (xanes_calc==1){

    for (spin=0; spin<=SpinP_switch; spin++){

      po = 0;
      loop_num = 0;
      ChemP_MAX = 20.0;  
      ChemP_MIN =-20.0;

      do {

	loop_num++;

	ChemP = 0.50*(ChemP_MAX + ChemP_MIN);
	Num_State = 0.0;

	for (kloop=0; kloop<T_knum; kloop++){

	  for (l=1; l<=MaxN; l++){

	    x = (EIGEN[spin][kloop][l] - ChemP)*Beta;

	    if (x<=-x_cut) x = -x_cut;
	    if (x_cut<=x)  x =  x_cut;
	    FermiF = FermiFunc(x,spin,l,&l,&x);
	    Num_State += FermiF*(double)T_k_op[kloop];
	  } 
	}  

	if (SpinP_switch==0)  Num_State = 2.0*Num_State/sum_weights;
	else                  Num_State = Num_State/sum_weights;
	Dnum = HOMO_XANES[spin] - Num_State;

	if (0.0<=Dnum) ChemP_MIN = ChemP;
	else           ChemP_MAX = ChemP;
	if (fabs(Dnum)<1.0e-12) po = 1;

      }
      while (po==0 && loop_num<1000);

      ChemP_XANES[spin] = ChemP;
      Cluster_HOMO[spin] = HOMO_XANES[spin];

    } /* spin loop */

    /* set ChemP */

    ChemP = 0.5*(ChemP_XANES[0] + ChemP_XANES[1]); 

  } /* end of if (xanes_calc==1) */

  /* start of else for if (xanes_calc==1) */

  else{

    if (measure_time) dtime(&Stime);

    double Beta_trial1;
  
    /* first, find ChemP at 3000 K */

    Beta_trial1 = 1.0/kB/(3000.0/eV2Hartree);

    po = 0;
    loop_num = 0;
    ChemP_MAX = 20.0;  
    ChemP_MIN =-20.0;

    do {

      loop_num++;

      ChemP = 0.50*(ChemP_MAX + ChemP_MIN);
      Num_State = 0.0;

      for (kloop=0; kloop<T_knum; kloop++){
	for (spin=0; spin<=SpinP_switch; spin++){
	  for (l=1; l<=MaxN; l++){

	    x = (EIGEN[spin][kloop][l] - ChemP)*Beta_trial1;

	    if (x<=-x_cut) x = -x_cut;
	    if (x_cut<=x)  x =  x_cut;
	    FermiF = FermiFunc(x,spin,l,&l,&x);

	    Num_State += FermiF*(double)T_k_op[kloop];

	  } 
	}  
      } 

      if (SpinP_switch==0) 
	Num_State = 2.0*Num_State/sum_weights;
      else 
	Num_State = Num_State/sum_weights;
 
      Dnum = TZ - Num_State - system_charge;

      if (0.0<=Dnum) ChemP_MIN = ChemP;
      else           ChemP_MAX = ChemP;
      if (fabs(Dnum)<1.0e-12) po = 1;

    }
    while (po==0 && loop_num<1000);

    /* second, find ChemP at the temperatue, starting from the previously found ChemP. */

    po = 0;
    loop_num = 0;
    ChemP_MAX = 20.0;  
    ChemP_MIN =-20.0;

    do {

      loop_num++;

      if (loop_num!=1){
	ChemP = 0.50*(ChemP_MAX + ChemP_MIN);
      }

      Num_State = 0.0;

      for (spin=0; spin<=SpinP_switch; spin++){
        for (kloop=0; kloop<T_knum; kloop++){
	  for (l=1; l<=MaxN; l++){

	    x = (EIGEN[spin][kloop][l] - ChemP)*Beta;

	    if (x<=-x_cut) x = -x_cut;
	    if (x_cut<=x)  x =  x_cut;
	    FermiF = FermiFunc(x,spin,l,&l,&x);

	    Num_State += FermiF*(double)T_k_op[kloop];

	  } 
	}  
      } 

      if (SpinP_switch==0) 
	Num_State = 2.0*Num_State/sum_weights;
      else 
	Num_State = Num_State/sum_weights;
 
      Dnum = TZ - Num_State - system_charge;

      if (0.0<=Dnum) ChemP_MIN = ChemP;
      else           ChemP_MAX = ChemP;
      if (fabs(Dnum)<1.0e-12) po = 1;

    }
    while (po==0 && loop_num<1000);

  } /* end of else of "if (xanes_calc==1)" */

  /* for the NEGF calculation */
  if (Solver==4 && TRAN_ChemP_Band==0) ChemP = 0.5*(ChemP_e[0]+ChemP_e[1]);

  /****************************************************
        band energy under the finite temperature
  ****************************************************/

  Eele0[0] = 0.0;
  Eele0[1] = 0.0;

  for (kloop=0; kloop<T_knum; kloop++){
    for (spin=0; spin<=SpinP_switch; spin++){
      for (l=1; l<=MaxN; l++){

	if (xanes_calc==1) 
          x = (EIGEN[spin][kloop][l] - ChemP_XANES[spin])*Beta;
        else 
          x = (EIGEN[spin][kloop][l] - ChemP)*Beta;

        if (x<=-x_cut) x = -x_cut;
	if (x_cut<=x)  x = x_cut;
	FermiF = FermiFunc(x,spin,l,&l,&x);

	Eele0[spin] += FermiF*EIGEN[spin][kloop][l]*(double)T_k_op[kloop];

      }
    }
  } 

  if (SpinP_switch==0){
    Eele0[0] = Eele0[0]/sum_weights;
    Eele0[1] = Eele0[0];
  }
  else {
    Eele0[0] = Eele0[0]/sum_weights;
    Eele0[1] = Eele0[1]/sum_weights;
  }

  Uele = Eele0[0] + Eele0[1];

  if (2<=level_stdout){
    printf("myid0=%2d ChemP=%lf, Eele0[0]=%lf, Eele0[1]=%lf\n",myid0,ChemP,Eele0[0],Eele0[1]);
  }

  if (measure_time){
    dtime(&Etime);
    time7 += Etime - Stime;
  }

  /****************************************************
         if all_knum==1, calculate CDM and EDM
  ****************************************************/

  if (measure_time) dtime(&Stime);

  if (all_knum==1){

    if (measure_time) dtime(&Stime0);

    /* calculation of ParDM used for CWF */

    if (ParDM_flag==1){

      spin = myworld1;    
      kloop = S_knum;
      Calculate_ParDM_AK1( myworld1, myworld2, numprocs0, 
			   myid0, myid1, myid2, size_H1, spin, kloop, 
			   ChemP, T_k_op, T_KGrids1, T_KGrids2, T_KGrids3, 
			   H1, is2, ie2, MP, EIGEN, EVec1, CDM1, 
			   ReEVec0, ImEVec0, ReEVec1, ImEVec1, MPI_CommWD1, 
			   Comm_World_StartID1 );
    }

    /* initialize CDM1 and EDM1 */

    for (i=0; i<size_H1; i++){
      CDM1[i] = 0.0;
      EDM1[i] = 0.0;
    }

    /* calculate CDM and EDM */

    spin = myworld1;
    kloop = S_knum;

    k1 = T_KGrids1[kloop];
    k2 = T_KGrids2[kloop];
    k3 = T_KGrids3[kloop];

    /* weight of k-point */ 

    kw = (double)T_k_op[kloop];

    /* pre-calculation of the Fermi function */

    po = 0;
    kmin = is2[myid2];
    kmax = ie2[myid2];

    for (k=is2[myid2]; k<=ie2[myid2]; k++){

      eig = EIGEN[spin][kloop][k];

      if (xanes_calc==1) 
        x = (eig - ChemP_XANES[spin])*Beta;
      else 
        x = (eig - ChemP)*Beta;

      if (x<=-x_cut) x = -x_cut;
      if (x_cut<=x)  x = x_cut;
      FermiF = FermiFunc(x,spin,k,&k,&x);

      tmp1 = sqrt(kw*FermiF);

      for (i1=1; i1<=n; i1++){
	i = (i1-1)*(ie2[myid2]-is2[myid2]+1) + k - is2[myid2];
	EVec1[spin][i].r *= tmp1;
	EVec1[spin][i].i *= tmp1;
      }

      /* find kmax */

      if ( FermiF<FermiEps && po==0 ) {
        kmax = k;
        po = 1;         
      }
    }    

    if (measure_time){
      dtime(&Etime0);
      time81 += Etime0 - Stime0;
      dtime(&Stime0);
    }

    /* store EIGEN to a temporary array */

    for (k=1; k<=MaxN; k++){
      TmpEIGEN[k] = EIGEN[spin][kloop][k];
    }
	
    /* calculation of CDM1 and EDM1 */ 

    p = 0;
    for (GA_AN=1; GA_AN<=atomnum; GA_AN++){

      wanA = WhatSpecies[GA_AN];
      tnoA = Spe_Total_CNO[wanA];
      Anum = MP[GA_AN];

      /* store EVec1 to temporary arrays */

      for (i=0; i<tnoA; i++){
        i1 = (Anum + i - 1)*(ie2[myid2]-is2[myid2]+1) - is2[myid2];
	for (k=kmin; k<=kmax; k++){
	  ReEVec0[i][k] = EVec1[spin][i1+k].r;
	  ImEVec0[i][k] = EVec1[spin][i1+k].i;
	}
      }

      for (LB_AN=0; LB_AN<=FNAN[GA_AN]; LB_AN++){

	GB_AN = natn[GA_AN][LB_AN];
	Rn = ncn[GA_AN][LB_AN];
	wanB = WhatSpecies[GB_AN];
	tnoB = Spe_Total_CNO[wanB];
	Bnum = MP[GB_AN];

	l1 = atv_ijk[Rn][1];
	l2 = atv_ijk[Rn][2];
	l3 = atv_ijk[Rn][3];
	kRn = k1*(double)l1 + k2*(double)l2 + k3*(double)l3;
	si = sin(2.0*PI*kRn);
	co = cos(2.0*PI*kRn);

	/* store EVec1 to temporary arrays */

	for (j=0; j<tnoB; j++){
          j1 = (Bnum + j - 1)*(ie2[myid2]-is2[myid2]+1) - is2[myid2];
	  for (k=kmin; k<=kmax; k++){
	    ReEVec1[j][k] = EVec1[spin][j1+k].r;
	    ImEVec1[j][k] = EVec1[spin][j1+k].i;
	  }
	}

	for (i=0; i<tnoA; i++){
	  for (j=0; j<tnoB; j++){

	    /***************************************************************
               Note that the imagiary part is zero, 
               since

               at k 
               A = (co + i si)(Re + i Im) = (co*Re - si*Im) + i (co*Im + si*Re) 
               at -k
               B = (co - i si)(Re - i Im) = (co*Re - si*Im) - i (co*Im + si*Re) 
               Thus, Re(A+B) = 2*(co*Re - si*Im)
                     Im(A+B) = 0
	    ***************************************************************/

	    d1 = 0.0;
	    d2 = 0.0;
	    d3 = 0.0;
	    d4 = 0.0;

	    for (k=kmin; k<=kmax; k++){

	      ReA = ReEVec0[i][k]*ReEVec1[j][k] + ImEVec0[i][k]*ImEVec1[j][k];
	      ImA = ReEVec0[i][k]*ImEVec1[j][k] - ImEVec0[i][k]*ReEVec1[j][k];

	      d1 += ReA;
	      d2 += ImA;
	      d3 += ReA*TmpEIGEN[k];
	      d4 += ImA*TmpEIGEN[k];
	    }

	    CDM1[p] += co*d1 - si*d2;
	    EDM1[p] += co*d3 - si*d4;

	    /* increment of p */
	    p++;  

	  }
	}
      }
    } /* GA_AN */

    if (measure_time){
      dtime(&Etime0);
      time82 += Etime0 - Stime0;
      dtime(&Stime0);
     }

    /* sum of CDM1 and EDM1 by Allreduce in MPI */

    MPI_Allreduce(CDM1, H1, size_H1, MPI_DOUBLE, MPI_SUM, MPI_CommWD1[myworld1]);
    for (i=0; i<size_H1; i++) CDM1[i] = H1[i];

    MPI_Allreduce(EDM1, H1, size_H1, MPI_DOUBLE, MPI_SUM, MPI_CommWD1[myworld1]);
    for (i=0; i<size_H1; i++) EDM1[i] = H1[i];

    if (measure_time){
      dtime(&Etime0);
      time83 += Etime0 - Stime0;
      dtime(&Stime0);
    }

    /* store DM1 to a proper place in CDM and EDM */

    p = 0;
    for (GA_AN=1; GA_AN<=atomnum; GA_AN++){

      MA_AN = F_G2M[GA_AN];
      wanA = WhatSpecies[GA_AN];
      tnoA = Spe_Total_CNO[wanA];
      Anum = MP[GA_AN];
      ID = G2ID[GA_AN];

      for (LB_AN=0; LB_AN<=FNAN[GA_AN]; LB_AN++){
	GB_AN = natn[GA_AN][LB_AN];
	wanB = WhatSpecies[GB_AN];
	tnoB = Spe_Total_CNO[wanB];
	Bnum = MP[GB_AN];

	if (myid0==ID){
         
	  for (i=0; i<tnoA; i++){
	    for (j=0; j<tnoB; j++){

              CDM[spin][MA_AN][LB_AN][i][j] = CDM1[p];
              EDM[spin][MA_AN][LB_AN][i][j] = EDM1[p];

	      /* increment of p */
	      p++;  
	    }
	  }
	}
	else{
	  for (i=0; i<tnoA; i++){
	    for (j=0; j<tnoB; j++){
	      /* increment of p */
	      p++;  
	    }
	  }
	}

      } /* LB_AN */
    } /* GA_AN */

    if (measure_time){
      dtime(&Etime0);
      time84 += Etime0 - Stime0;
      dtime(&Stime0);
    }

    /* if necessary, MPI communication of CDM and EDM */

    if (1<numprocs0 && SpinP_switch==1){

      /* set spin */

      if (myworld1==0){
	spin = 1;
      }
      else{
	spin = 0;
      } 

      /* communicate CDM1 and EDM1 */

      for (i=0; i<=1; i++){
    
	IDS = Comm_World_StartID1[i%2];
	IDR = Comm_World_StartID1[(i+1)%2];

	if (myid0==IDS){
	  MPI_Isend(&CDM1[0], size_H1, MPI_DOUBLE, IDR, tag, mpi_comm_level1, &request);
	}

	if (myid0==IDR){
	  MPI_Recv(&H1[0], size_H1, MPI_DOUBLE, IDS, tag, mpi_comm_level1, &stat);
	}

	if (myid0==IDS){
	  MPI_Wait(&request,&stat);
	}

	if (myid0==IDS){
	  MPI_Isend(&EDM1[0], size_H1, MPI_DOUBLE, IDR, tag, mpi_comm_level1, &request);
	}

	if (myid0==IDR){
	  MPI_Recv(&S1[0], size_H1, MPI_DOUBLE, IDS, tag, mpi_comm_level1, &stat);
	}

	if (myid0==IDS){
	  MPI_Wait(&request,&stat);
	}
      }

      MPI_Bcast(&H1[0], size_H1, MPI_DOUBLE, 0, MPI_CommWD1[myworld1]);
      MPI_Bcast(&S1[0], size_H1, MPI_DOUBLE, 0, MPI_CommWD1[myworld1]);

      /* put CDM1 and EDM1 into CDM and EDM */

      k = 0;
      for (GA_AN=1; GA_AN<=atomnum; GA_AN++){

	MA_AN = F_G2M[GA_AN]; 
	wanA = WhatSpecies[GA_AN];
	tnoA = Spe_Total_CNO[wanA];

	for (LB_AN=0; LB_AN<=FNAN[GA_AN]; LB_AN++){

	  GB_AN = natn[GA_AN][LB_AN];
	  wanB = WhatSpecies[GB_AN];
	  tnoB = Spe_Total_CNO[wanB];

	  for (i=0; i<tnoA; i++){
	    for (j=0; j<tnoB; j++){

	      if (1<=MA_AN && MA_AN<=Matomnum){   
		CDM[spin][MA_AN][LB_AN][i][j] = H1[k];
                EDM[spin][MA_AN][LB_AN][i][j] = S1[k];
	      }

	      k++;

	    }
	  }
	}
      }
    }

    if (measure_time){
      dtime(&Etime0);
      time85 += Etime0 - Stime0;
    }

  } /* if (all_knum==1) */


  if (measure_time){
    dtime(&Etime);
    time8 += Etime - Stime;
  }

  dtime(&EiloopTime);

  if (myid0==Host_ID && 0<level_stdout){
    printf("<Band_DFT>  Eigen, time=%lf\n", EiloopTime-SiloopTime);fflush(stdout);
  }

  dtime(&SiloopTime);

  /******************************************************************
  *******************************************************************
     if (all_knum!=1)
     Build the density matrix after determining the chemical potential.
  *******************************************************************
  ******************************************************************/

  if (all_knum!=1){

    /* spin=myworld1 */

    spin = myworld1;

  diagonalize2:

    if (!band_vectors_ready(cache)){
      Get_OneD_HS_Col(1, CntOLP, S1, MP, order_GA, My_NZeros, SP_NZeros, SP_Atoms);
      size_H1 = gather_spin(&band, nh, spin, gather_both, CDM1);
    }

    /* initialize CDM1 and EDM1 */

    for (i=0; i<size_H1; i++){
      CDM1[i] = 0.0;
      EDM1[i] = 0.0;
    }

    /* initialize CDM, EDM, and iDM */

    for (MA_AN=1; MA_AN<=Matomnum; MA_AN++){
      GA_AN = M2G[MA_AN];    
      wanA = WhatSpecies[GA_AN];
      tnoA = Spe_Total_CNO[wanA];
      Anum = MP[GA_AN];
      for (LB_AN=0; LB_AN<=FNAN[GA_AN]; LB_AN++){
	GB_AN = natn[GA_AN][LB_AN];
	wanB = WhatSpecies[GB_AN];
	tnoB = Spe_Total_CNO[wanB];
	Bnum = MP[GB_AN];

	for (i=0; i<tnoA; i++){
	  for (j=0; j<tnoB; j++){
	    CDM[spin][MA_AN][LB_AN][i][j] = 0.0;
            EDM[spin][MA_AN][LB_AN][i][j] = 0.0;

	    iDM[0][0][MA_AN][LB_AN][i][j] = 0.0;
	    iDM[0][1][MA_AN][LB_AN][i][j] = 0.0;
	  }
	}
      }
    }

    /* for kloop */

    for (kloop0=0; kloop0<num_kloop0; kloop0++){

      kloop = kloop0 + S_knum;

      k1 = T_KGrids1[kloop];
      k2 = T_KGrids2[kloop];
      k3 = T_KGrids3[kloop];

      dcomplex *saved = band_vectors(cache, local_spins==1 ? 0 : spin, kloop0);
      if (saved){
        band_unpack_vectors(EVec1[spin], saved, n, MaxN);
      }
      else {
        solve_point(&band, k1, k2, k3, 1, NULL, &time9, &time3, &time10);
        back_transform(&band, NULL);
        memcpy(EVec1[spin], Hs, (size_t)na_rows*na_cols*sizeof(*Hs));
      }

      if (measure_time) dtime(&Stime);

      /* calculation of ParDM used for CWF */

      if (ParDM_flag==1){
	Calculate_ParDM_NonAK1(spin,kloop,MaxN,MP,T_k_op,T_KGrids1,T_KGrids2,T_KGrids3,
                               EIGEN,EVec1,ParDM1,ReEVec0,ImEVec0,ReEVec1,ImEVec1);
      }

      /* weight of k-point */ 

      kw = (double)T_k_op[kloop];

      po = 0;
      kmin = 1;
      kmax = MaxN;

      if (measure_time) dtime(&Stime1);

      for (k=1; k<=MaxN; k++){

	eig = EIGEN[spin][kloop][k];

        if (xanes_calc==1) 
  	  x = (eig - ChemP_XANES[spin])*Beta;
        else 
  	  x = (eig - ChemP)*Beta;

	if (x<=-x_cut) x = -x_cut;
	if (x_cut<=x)  x = x_cut;
	FermiF = FermiFunc(x,spin,k,&k,&x);

	tmp1 = sqrt(kw*FermiF);

	for (i1=1; i1<=n; i1++){
	  i = (i1-1)*n + k - 1;
	  EVec1[spin][i].r *= tmp1;
	  EVec1[spin][i].i *= tmp1;
	}

	/* find kmax */

	if ( FermiF<FermiEps && po==0 ) {
	  kmax = k;
	  po = 1;         
	}
      }    

      if (measure_time){
        dtime(&Etime1);
        time11A += Etime1 - Stime1;
        dtime(&Stime1);
      }

      /* store EIGEN to a temporary array */

      for (k=1; k<=MaxN; k++){
        TmpEIGEN[k] = EIGEN[spin][kloop][k];
      }

      /* calculation of CDM1 and EDM1 */ 

      p = 0;
      for (GA_AN=1; GA_AN<=atomnum; GA_AN++){

	wanA = WhatSpecies[GA_AN];
	tnoA = Spe_Total_CNO[wanA];
	Anum = MP[GA_AN];

        /* store EVec1 to temporary arrays */

        for (i=0; i<tnoA; i++){
          i1 = (Anum + i - 1)*n - 1;
          for (k=1; k<=MaxN; k++){
            ReEVec0[i][k] = EVec1[spin][i1+k].r;
            ImEVec0[i][k] = EVec1[spin][i1+k].i;
          }
        }

	for (LB_AN=0; LB_AN<=FNAN[GA_AN]; LB_AN++){

	  GB_AN = natn[GA_AN][LB_AN];
	  Rn = ncn[GA_AN][LB_AN];
	  wanB = WhatSpecies[GB_AN];
	  tnoB = Spe_Total_CNO[wanB];
	  Bnum = MP[GB_AN];

	  l1 = atv_ijk[Rn][1];
	  l2 = atv_ijk[Rn][2];
	  l3 = atv_ijk[Rn][3];
	  kRn = k1*(double)l1 + k2*(double)l2 + k3*(double)l3;
	  si = sin(2.0*PI*kRn);
	  co = cos(2.0*PI*kRn);

          /* store EVec1 to temporary arrays */

          for (j=0; j<tnoB; j++){
            j1 = (Bnum + j - 1)*n - 1;
            for (k=1; k<=MaxN; k++){
              ReEVec1[j][k] = EVec1[spin][j1+k].r;
              ImEVec1[j][k] = EVec1[spin][j1+k].i;
            }
          }

	  for (i=0; i<tnoA; i++){
	    for (j=0; j<tnoB; j++){

	      /***************************************************************
               Note that the imaginary part is zero, 
               since

               at k 
               A = (co + i si)(Re + i Im) = (co*Re - si*Im) + i (co*Im + si*Re) 
               at -k
               B = (co - i si)(Re - i Im) = (co*Re - si*Im) - i (co*Im + si*Re) 
               Thus, Re(A+B) = 2*(co*Re - si*Im)
                     Im(A+B) = 0
	      ***************************************************************/

	      d1 = 0.0;
	      d2 = 0.0;
	      d3 = 0.0;
	      d4 = 0.0;

	      for (k=1; k<=MaxN; k++){

                ReA = ReEVec0[i][k]*ReEVec1[j][k] + ImEVec0[i][k]*ImEVec1[j][k];
                ImA = ReEVec0[i][k]*ImEVec1[j][k] - ImEVec0[i][k]*ReEVec1[j][k];

                d1 += ReA;
                d2 += ImA;
                d3 += ReA*TmpEIGEN[k];
                d4 += ImA*TmpEIGEN[k];
	      }

              CDM1[p] += co*d1 - si*d2;
              EDM1[p] += co*d3 - si*d4;

              /* increment of p */
	      p++;  

	    }
	  }
	}
      } /* GA_AN */

      if (measure_time){
        dtime(&Etime1);
        time11B += Etime1 - Stime1;

        dtime(&Etime);
        time11 += Etime - Stime;
      }

    } /* kloop0 */

    /*******************************************************
         sum of CDM1 and EDM1 by Allreduce in MPI
    *******************************************************/

    if (measure_time) dtime(&Stime);

    MPI_Allreduce(&CDM1[0], &H1[0], size_H1, MPI_DOUBLE, MPI_SUM, MPI_CommWD1[myworld1]);
    MPI_Allreduce(&EDM1[0], &S1[0], size_H1, MPI_DOUBLE, MPI_SUM, MPI_CommWD1[myworld1]);
    if (ParDM_flag==1){
      MPI_Allreduce(MPI_IN_PLACE, ParDM1, size_H1, MPI_DOUBLE, MPI_SUM, MPI_CommWD1[myworld1]);
    }

    /* CDM and EDM */

    k = 0;
    for (GA_AN=1; GA_AN<=atomnum; GA_AN++){

      MA_AN = F_G2M[GA_AN]; 
      wanA = WhatSpecies[GA_AN];
      tnoA = Spe_Total_CNO[wanA];
      ID = G2ID[GA_AN];

      for (LB_AN=0; LB_AN<=FNAN[GA_AN]; LB_AN++){

	GB_AN = natn[GA_AN][LB_AN];
	wanB = WhatSpecies[GB_AN];
	tnoB = Spe_Total_CNO[wanB];

	if (myid0==ID){

	  for (i=0; i<tnoA; i++){
	    for (j=0; j<tnoB; j++){
	      CDM[spin][MA_AN][LB_AN][i][j] = H1[k];
              EDM[spin][MA_AN][LB_AN][i][j] = S1[k];
              if (ParDM_flag==1) ParDM[spin][MA_AN][LB_AN][i][j] = ParDM1[k];

	      k++;
	    }
	  }
	}

	else{
	  for (i=0; i<tnoA; i++){
	    for (j=0; j<tnoB; j++){
	      k++;
	    }
	  }
	}
      }
    }

    if (measure_time){
      dtime(&Etime);
      time12 += Etime - Stime;
    }

    if (SpinP_switch==1 && numprocs0==1 && spin==0){
      spin++;  
      goto diagonalize2; 
    }

    /* if necessary, MPI communication of CDM and EDM */

    if (1<numprocs0 && SpinP_switch==1){

      /* set spin */

      if (myworld1==0){
	spin = 1;
      }
      else{
	spin = 0;
      } 

      /* communicate CDM1 and EDM1 */

      for (i=0; i<=1; i++){
    
	IDS = Comm_World_StartID1[i%2];
	IDR = Comm_World_StartID1[(i+1)%2];

	if (myid0==IDS){
	  MPI_Isend(&H1[0], size_H1, MPI_DOUBLE, IDR, tag, mpi_comm_level1, &request);
	}

	if (myid0==IDR){
	  MPI_Recv(&CDM1[0], size_H1, MPI_DOUBLE, IDS, tag, mpi_comm_level1, &stat);
	}

	if (myid0==IDS){
	  MPI_Wait(&request,&stat);
	}

	if (myid0==IDS){
	  MPI_Isend(&S1[0], size_H1, MPI_DOUBLE, IDR, tag, mpi_comm_level1, &request);
	}

	if (myid0==IDR){
	  MPI_Recv(&EDM1[0], size_H1, MPI_DOUBLE, IDS, tag, mpi_comm_level1, &stat);
	}

	if (myid0==IDS){
	  MPI_Wait(&request,&stat);
	}
      }

      MPI_Bcast(&CDM1[0], size_H1, MPI_DOUBLE, 0, MPI_CommWD1[myworld1]);
      MPI_Bcast(&EDM1[0], size_H1, MPI_DOUBLE, 0, MPI_CommWD1[myworld1]);

      /* put CDM1 and EDM1 into CDM and EDM */

      k = 0;
      for (GA_AN=1; GA_AN<=atomnum; GA_AN++){

	MA_AN = F_G2M[GA_AN]; 
	wanA = WhatSpecies[GA_AN];
	tnoA = Spe_Total_CNO[wanA];

	for (LB_AN=0; LB_AN<=FNAN[GA_AN]; LB_AN++){

	  GB_AN = natn[GA_AN][LB_AN];
	  wanB = WhatSpecies[GB_AN];
	  tnoB = Spe_Total_CNO[wanB];

	  for (i=0; i<tnoA; i++){
	    for (j=0; j<tnoB; j++){

	      if (1<=MA_AN && MA_AN<=Matomnum){   
		CDM[spin][MA_AN][LB_AN][i][j] = CDM1[k];
                EDM[spin][MA_AN][LB_AN][i][j] = EDM1[k];
	      }

	      k++;

	    }
	  }
	}
      }
    }

    /* In case of ParDM */

    if (1<numprocs0 && SpinP_switch==1 && ParDM_flag==1){

      /* set spin */

      if (myworld1==0){
	spin = 1;
      }
      else{
	spin = 0;
      } 

      /* communicate CDM1 and EDM1 */

      for (i=0; i<=1; i++){
    
	IDS = Comm_World_StartID1[i%2];
	IDR = Comm_World_StartID1[(i+1)%2];

	if (myid0==IDS){
	  MPI_Isend(ParDM1, size_H1, MPI_DOUBLE, IDR, tag, mpi_comm_level1, &request);
	}

	if (myid0==IDR){
	  MPI_Recv(H1, size_H1, MPI_DOUBLE, IDS, tag, mpi_comm_level1, &stat);
	}

	if (myid0==IDS){
	  MPI_Wait(&request,&stat);
	}
      }

      MPI_Bcast(H1, size_H1, MPI_DOUBLE, 0, MPI_CommWD1[myworld1]);

      /* put H1 into ParDM */

      k = 0;
      for (GA_AN=1; GA_AN<=atomnum; GA_AN++){

	MA_AN = F_G2M[GA_AN]; 
	wanA = WhatSpecies[GA_AN];
	tnoA = Spe_Total_CNO[wanA];

	for (LB_AN=0; LB_AN<=FNAN[GA_AN]; LB_AN++){

	  GB_AN = natn[GA_AN][LB_AN];
	  wanB = WhatSpecies[GB_AN];
	  tnoB = Spe_Total_CNO[wanB];

	  for (i=0; i<tnoA; i++){
	    for (j=0; j<tnoB; j++){

	      if (1<=MA_AN && MA_AN<=Matomnum){   
		ParDM[spin][MA_AN][LB_AN][i][j] = H1[k];
	      }

	      k++;

	    }
	  }
	}
      }
    }

  } /* if (all_knum!=1) */

  /****************************************************
           normalization of CDM, EDM, and iDM 
  ****************************************************/

  dtime(&EiloopTime);

  if (myid0==Host_ID && 0<level_stdout){
    printf("<Band_DFT>  DM, time=%lf\n", EiloopTime-SiloopTime);fflush(stdout);
  }

  dum = 1.0/sum_weights;

  for (spin=0; spin<=SpinP_switch; spin++){
    for (MA_AN=1; MA_AN<=Matomnum; MA_AN++){
      GA_AN = M2G[MA_AN];    
      wanA = WhatSpecies[GA_AN];
      tnoA = Spe_Total_CNO[wanA];
      Anum = MP[GA_AN];
      for (LB_AN=0; LB_AN<=FNAN[GA_AN]; LB_AN++){
	GB_AN = natn[GA_AN][LB_AN];
	wanB = WhatSpecies[GB_AN];
	tnoB = Spe_Total_CNO[wanB];
	Bnum = MP[GB_AN];

	for (i=0; i<tnoA; i++){
	  for (j=0; j<tnoB; j++){
	    CDM[spin][MA_AN][LB_AN][i][j]    = CDM[spin][MA_AN][LB_AN][i][j]*dum;
	    EDM[spin][MA_AN][LB_AN][i][j]    = EDM[spin][MA_AN][LB_AN][i][j]*dum;
	    iDM[0][spin][MA_AN][LB_AN][i][j] = iDM[0][spin][MA_AN][LB_AN][i][j]*dum;

            if (ParDM_flag==1){
  	      ParDM[spin][MA_AN][LB_AN][i][j] = ParDM[spin][MA_AN][LB_AN][i][j]*dum;
	    }
	  }
	}
      }
    }
  }

  /*
  if (ParDM_flag==1){

    if (myid0==0){
   
    for (spin=0; spin<=SpinP_switch; spin++){
      for (MA_AN=1; MA_AN<=Matomnum; MA_AN++){
	GA_AN = M2G[MA_AN];    
	wanA = WhatSpecies[GA_AN];
	tnoA = Spe_Total_CNO[wanA];
	Anum = MP[GA_AN];
	for (LB_AN=0; LB_AN<=FNAN[GA_AN]; LB_AN++){
	  GB_AN = natn[GA_AN][LB_AN];
	  wanB = WhatSpecies[GB_AN];
	  tnoB = Spe_Total_CNO[wanB];
	  Bnum = MP[GB_AN];

          printf("\nCDM spin=%2d GA_AN=%2d LB_AN=%2d\n",spin,GA_AN,LB_AN);
	  for (i=0; i<tnoA; i++){
	    for (j=0; j<tnoB; j++){
	      printf("%6.3f ",CDM[spin][MA_AN][LB_AN][i][j]);
	    }
            printf("\n");
	  }

          printf("ParDM spin=%2d GA_AN=%2d LB_AN=%2d\n",spin,GA_AN,LB_AN);
	  for (i=0; i<tnoA; i++){
	    for (j=0; j<tnoB; j++){
	      printf("%6.3f ",ParDM[spin][MA_AN][LB_AN][i][j]);
	    }
            printf("\n");
	  }

	}
      }
    }
    }

    MPI_Finalize();
    exit(0);
  }
  */

  /****************************************************
                       bond-energies
  ****************************************************/

  My_Eele1[0] = 0.0;
  My_Eele1[1] = 0.0;
  for (MA_AN=1; MA_AN<=Matomnum; MA_AN++){
    GA_AN = M2G[MA_AN];    
    wanA = WhatSpecies[GA_AN];
    tnoA = Spe_Total_CNO[wanA];

    for (j=0; j<=FNAN[GA_AN]; j++){
      GB_AN = natn[GA_AN][j];  
      wanB = WhatSpecies[GB_AN];
      tnoB = Spe_Total_CNO[wanB];

      for (k=0; k<tnoA; k++){
	for (l=0; l<tnoB; l++){
	  for (spin=0; spin<=SpinP_switch; spin++){
	    My_Eele1[spin] += CDM[spin][MA_AN][j][k][l]*nh[spin][MA_AN][j][k][l];
	  }
	}
      }
    }
  }

  /* MPI, My_Eele1 */
  MPI_Barrier(mpi_comm_level1);
  for (spin=0; spin<=SpinP_switch; spin++){
    MPI_Allreduce(&My_Eele1[spin], &Eele1[spin], 1, MPI_DOUBLE,
                   MPI_SUM, mpi_comm_level1);
  }

  if (SpinP_switch==0){
    Eele1[1] = Eele1[0];
  }

  if (3<=level_stdout && myid0==Host_ID){
    printf("Eele00=%15.12f Eele01=%15.12f\n",Eele0[0],Eele0[1]);
    printf("Eele10=%15.12f Eele11=%15.12f\n",Eele1[0],Eele1[1]);
  }

  /****************************************************
                        output
  ****************************************************/

  if (myid0==Host_ID){
  
    strcpy(file_EV,".EV");
    fnjoint(filepath,filename,file_EV);

    if ((fp_EV = fopen(file_EV,"w")) != NULL){

      setvbuf(fp_EV,buf,_IOFBF,fp_bsize); 

      fprintf(fp_EV,"\n");
      fprintf(fp_EV,"***********************************************************\n");
      fprintf(fp_EV,"***********************************************************\n");
      fprintf(fp_EV,"           Eigenvalues (Hartree) of SCF KS-eq.           \n");
      fprintf(fp_EV,"***********************************************************\n");
      fprintf(fp_EV,"***********************************************************\n\n");
      fprintf(fp_EV,"   Chemical Potential (Hartree) = %18.14f\n",ChemP);
      fprintf(fp_EV,"   Number of States             = %18.14f\n",Num_State);
      fprintf(fp_EV,"   Eigenvalues\n");
      fprintf(fp_EV,"              Up-spin           Down-spin\n");

      for (kloop=0; kloop<T_knum; kloop++){

	k1 = T_KGrids1[kloop];
	k2 = T_KGrids2[kloop];
	k3 = T_KGrids3[kloop];

	if (0<T_k_op[kloop]){

	  fprintf(fp_EV,"\n");
	  fprintf(fp_EV,"   kloop=%i\n",kloop);
	  fprintf(fp_EV,"   k1=%10.5f k2=%10.5f k3=%10.5f\n\n",k1,k2,k3);
	  for (l=1; l<=MaxN; l++){
	    if (SpinP_switch==0){
	      fprintf(fp_EV,"%5d  %18.14f %18.14f\n",
		      l,EIGEN[0][kloop][l],EIGEN[0][kloop][l]);
	    }
	    else if (SpinP_switch==1){
	      fprintf(fp_EV,"%5d  %18.14f %18.14f\n",
		      l,EIGEN[0][kloop][l],EIGEN[1][kloop][l]);
	    }
	  }
	}
      }
      fclose(fp_EV);
    }
    else{
      printf("Failure of saving the EV file.\n");
      fclose(fp_EV);
    }  
  }

  /****************************************************
                       free arrays
  ****************************************************/

  if (all_knum==1){

    free(ie2);
    free(is2);
  }

  free(SP_Atoms);
  free(SP_NZeros);
  free(My_NZeros);

  free(TmpEIGEN);

  for (i=0; i<List_YOUSO[7]; i++){
    free(ReEVec0[i]);
  }
  free(ReEVec0);

  for (i=0; i<List_YOUSO[7]; i++){
    free(ImEVec0[i]);
  }
  free(ImEVec0);

  for (i=0; i<List_YOUSO[7]; i++){
    free(ReEVec1[i]);
  }
  free(ReEVec1);

  for (i=0; i<List_YOUSO[7]; i++){
    free(ImEVec1[i]);
  }
  free(ImEVec1);

  if (ParDM_flag==1){
    free(ParDM1);
  }

  /* for PrintMemory and allocation */
  firsttime=0;

  /* for elapsed time */

  if (measure_time){
    printf("myid0=%2d time1 =%9.4f\n",myid0,time1);fflush(stdout);
    printf("myid0=%2d time2 =%9.4f\n",myid0,time2);fflush(stdout);
    printf("myid0=%2d time3 =%9.4f\n",myid0,time3);fflush(stdout);
    printf("myid0=%2d time4 =%9.4f\n",myid0,time4);fflush(stdout);
    printf("myid0=%2d time5 =%9.4f\n",myid0,time5);fflush(stdout);
    printf("myid0=%2d time6 =%9.4f\n",myid0,time6);fflush(stdout);
    printf("myid0=%2d time7 =%9.4f\n",myid0,time7);fflush(stdout);
    printf("myid0=%2d time8 =%9.4f\n",myid0,time8);fflush(stdout);
    printf("myid0=%2d time81=%9.4f\n",myid0,time81);fflush(stdout);
    printf("myid0=%2d time82=%9.4f\n",myid0,time82);fflush(stdout);
    printf("myid0=%2d time83=%9.4f\n",myid0,time83);fflush(stdout);
    printf("myid0=%2d time84=%9.4f\n",myid0,time84);fflush(stdout);
    printf("myid0=%2d time85=%9.4f\n",myid0,time85);fflush(stdout);
    printf("myid0=%2d time9 =%9.4f\n",myid0,time9);fflush(stdout);
    printf("myid0=%2d time10=%9.4f\n",myid0,time10);fflush(stdout);
    printf("myid0=%2d time11=%9.4f\n",myid0,time11);fflush(stdout);
    printf("myid0=%2d time11A=%9.4f\n",myid0,time11A);fflush(stdout);
    printf("myid0=%2d time11B=%9.4f\n",myid0,time11B);fflush(stdout);
    printf("myid0=%2d time12=%9.4f\n",myid0,time12);fflush(stdout);
  }

  MPI_Barrier(mpi_comm_level1);
  band_grid_close(&grid);
  dtime(&TEtime);
  time0 = TEtime - TStime;
  return time0;
}





void Calculate_ParDM_AK1( int myworld1, int myworld2, int numprocs0,
			  int myid0, int myid1, int myid2, int size_H1,
			  int spin, int kloop, double ChemP, 
			  int *T_k_op, 
			  double *T_KGrids1, double *T_KGrids2, double *T_KGrids3, 
			  double *H1, int *is2, int *ie2, int *MP,
			  double ***EIGEN, dcomplex **EVec1, double *CDM1,
			  double **ReEVec0, double **ImEVec0, 
			  double **ReEVec1, double **ImEVec1,
			  MPI_Comm *MPI_CommWD1, int *Comm_World_StartID1 ) 
{
  int n,p,i,j,i1,j1,k,GA_AN,wanA,tnoA,Anum;
  int LB_AN,GB_AN,Rn,wanB,tnoB,Bnum;  
  int kmin,kmax,l1,l2,l3,MA_AN,ID;
  double kw,k1,k2,k3,d1,d2,si,co,x,kRn;
  double e,b0,b1,e0,e1,ReA,ImA,*windowF;
  int tag=999,IDS,IDR;
  MPI_Status stat;
  MPI_Request request;

  /* find n */

  n = 0;
  for (i=1; i<=atomnum; i++){
    wanA  = WhatSpecies[i];
    n += Spe_Total_CNO[wanA];
  }

  /* allocation of windowF */

  windowF = (double*)malloc(sizeof(double)*(n+1));

  /* set kmin and kmax */

  kmin = is2[myid2];
  kmax = ie2[myid2];

  /* initialize CDM1 */

  for (i=0; i<size_H1; i++){ CDM1[i] = 0.0; }

  /* weight of k-point */ 

  kw = (double)T_k_op[kloop];

  for (k=kmin; k<=kmax; k++) windowF[k] = band_window(EIGEN[spin][kloop][k]);

  /* get k1, k2, k3 */
  
  k1 = T_KGrids1[kloop];
  k2 = T_KGrids2[kloop];
  k3 = T_KGrids3[kloop];

  /* calculation of ParDM */ 

  p = 0;
  for (GA_AN=1; GA_AN<=atomnum; GA_AN++){

    wanA = WhatSpecies[GA_AN];
    tnoA = Spe_Total_CNO[wanA];
    Anum = MP[GA_AN];

    /* store EVec1 to temporary arrays */

    for (i=0; i<tnoA; i++){
      i1 = (Anum + i - 1)*(ie2[myid2]-is2[myid2]+1) - is2[myid2];
      for (k=kmin; k<=kmax; k++){
	ReEVec0[i][k] = EVec1[spin][i1+k].r;
	ImEVec0[i][k] = EVec1[spin][i1+k].i;
      }
    }

    for (LB_AN=0; LB_AN<=FNAN[GA_AN]; LB_AN++){

      GB_AN = natn[GA_AN][LB_AN];
      Rn = ncn[GA_AN][LB_AN];
      wanB = WhatSpecies[GB_AN];
      tnoB = Spe_Total_CNO[wanB];
      Bnum = MP[GB_AN];

      l1 = atv_ijk[Rn][1];
      l2 = atv_ijk[Rn][2];
      l3 = atv_ijk[Rn][3];
      kRn = k1*(double)l1 + k2*(double)l2 + k3*(double)l3;
      si = sin(2.0*PI*kRn);
      co = cos(2.0*PI*kRn);

      /* store EVec1 to temporary arrays */

      for (j=0; j<tnoB; j++){
	j1 = (Bnum + j - 1)*(ie2[myid2]-is2[myid2]+1) - is2[myid2];
	for (k=kmin; k<=kmax; k++){
	  ReEVec1[j][k] = EVec1[spin][j1+k].r;
	  ImEVec1[j][k] = EVec1[spin][j1+k].i;
	}
      }

      for (i=0; i<tnoA; i++){
	for (j=0; j<tnoB; j++){

	  /***************************************************************
           Note that the imagiary part is zero, 
           since

           at k 
           A = (co + i si)(Re + i Im) = (co*Re - si*Im) + i (co*Im + si*Re) 
           at -k
           B = (co - i si)(Re - i Im) = (co*Re - si*Im) - i (co*Im + si*Re) 
           Thus, Re(A+B) = 2*(co*Re - si*Im)
                 Im(A+B) = 0
	  ***************************************************************/

	  d1 = 0.0;
	  d2 = 0.0;

	  for (k=kmin; k<=kmax; k++){

	    ReA = ReEVec0[i][k]*ReEVec1[j][k] + ImEVec0[i][k]*ImEVec1[j][k];
	    ImA = ReEVec0[i][k]*ImEVec1[j][k] - ImEVec0[i][k]*ReEVec1[j][k];

	    d1 += ReA*windowF[k];
	    d2 += ImA*windowF[k];
	  }

	  CDM1[p] += kw*(co*d1 - si*d2);

	  /* increment of p */
	  p++;  

	}
      }
    }
  } /* GA_AN */

  /* sum of CDM1 and EDM1 by Allreduce in MPI */

  MPI_Allreduce(MPI_IN_PLACE, CDM1, size_H1, MPI_DOUBLE, MPI_SUM, MPI_CommWD1[myworld1]);

  /* store DM1 to a proper place in ParDM and EDM */

  p = 0;
  for (GA_AN=1; GA_AN<=atomnum; GA_AN++){

    MA_AN = F_G2M[GA_AN];
    wanA = WhatSpecies[GA_AN];
    tnoA = Spe_Total_CNO[wanA];
    Anum = MP[GA_AN];
    ID = G2ID[GA_AN];

    for (LB_AN=0; LB_AN<=FNAN[GA_AN]; LB_AN++){
      GB_AN = natn[GA_AN][LB_AN];
      wanB = WhatSpecies[GB_AN];
      tnoB = Spe_Total_CNO[wanB];
      Bnum = MP[GB_AN];

      if (myid0==ID){
         
	for (i=0; i<tnoA; i++){
	  for (j=0; j<tnoB; j++){

	    ParDM[spin][MA_AN][LB_AN][i][j] = CDM1[p];

	    /* increment of p */
	    p++;  
	  }
	}
      }
      else{
	for (i=0; i<tnoA; i++){
	  for (j=0; j<tnoB; j++){
	    /* increment of p */
	    p++;  
	  }
	}
      }

    } /* LB_AN */
  } /* GA_AN */

  /* if necessary, MPI communication of CDM and EDM */

  if (1<numprocs0 && SpinP_switch==1){

    /* set spin */

    if (myworld1==0){
      spin = 1;
    }
    else{
      spin = 0;
    } 

    /* communicate CDM1 and EDM1 */

    for (i=0; i<=1; i++){
    
      IDS = Comm_World_StartID1[i%2];
      IDR = Comm_World_StartID1[(i+1)%2];

      if (myid0==IDS){
	MPI_Isend(&CDM1[0], size_H1, MPI_DOUBLE, IDR, tag, mpi_comm_level1, &request);
      }

      if (myid0==IDR){
	MPI_Recv(&H1[0], size_H1, MPI_DOUBLE, IDS, tag, mpi_comm_level1, &stat);
      }

      if (myid0==IDS){
	MPI_Wait(&request,&stat);
      }
    }

    MPI_Bcast(&H1[0], size_H1, MPI_DOUBLE, 0, MPI_CommWD1[myworld1]);

    /* put H1 into CDM */

    k = 0;
    for (GA_AN=1; GA_AN<=atomnum; GA_AN++){

      MA_AN = F_G2M[GA_AN]; 
      wanA = WhatSpecies[GA_AN];
      tnoA = Spe_Total_CNO[wanA];

      for (LB_AN=0; LB_AN<=FNAN[GA_AN]; LB_AN++){

	GB_AN = natn[GA_AN][LB_AN];
	wanB = WhatSpecies[GB_AN];
	tnoB = Spe_Total_CNO[wanB];

	for (i=0; i<tnoA; i++){
	  for (j=0; j<tnoB; j++){

	    if (1<=MA_AN && MA_AN<=Matomnum){   
	      ParDM[spin][MA_AN][LB_AN][i][j] = H1[k];
	    }

	    k++;

	  }
	}
      }
    }
  }

  /* freeing of windowF */

  free(windowF);

}


void Calculate_ParDM_NonAK1(int spin, int kloop, int MaxN, int *MP,
			    int *T_k_op, 
			    double *T_KGrids1, double *T_KGrids2, double *T_KGrids3, 
		  	    double ***EIGEN, dcomplex **EVec1, double *ParDM1,
			    double **ReEVec0, double **ImEVec0, 
			    double **ReEVec1, double **ImEVec1)
{
  int p,i,j,k,GA_AN,wanA,tnoA,wanB,tnoB,Anum,Bnum,GB_AN;
  int kmin,kmax,l1,l2,l3,Rn,i1,j1,n,LB_AN;
  double e0,e1,e,b0,b1;
  double kw,co,si,kRn,d1,d2,*windowF;
  double ReA,ImA,k1,k2,k3,eig,x;

  /* find n */

  n = 0;
  for (i=1; i<=atomnum; i++){
    wanA  = WhatSpecies[i];
    n += Spe_Total_CNO[wanA];
  }

  /* allocation of windowF */

  windowF = (double*)malloc(sizeof(double)*(n+1));

  /* set parameters */
 
  kw = (double)T_k_op[kloop];
  kmin = 1;
  kmax = MaxN;
  k1 = T_KGrids1[kloop];
  k2 = T_KGrids2[kloop];
  k3 = T_KGrids3[kloop];

  for (k=kmin; k<=kmax; k++) windowF[k] = band_window(EIGEN[spin][kloop][k]);

  /* calculation of ParDM */ 

  p = 0;
  for (GA_AN=1; GA_AN<=atomnum; GA_AN++){

    wanA = WhatSpecies[GA_AN];
    tnoA = Spe_Total_CNO[wanA];
    Anum = MP[GA_AN];

    /* store EVec1 to temporary arrays */

    for (i=0; i<tnoA; i++){
      i1 = (Anum + i - 1)*n - 1;
      for (k=1; k<=MaxN; k++){
	ReEVec0[i][k] = EVec1[spin][i1+k].r;
	ImEVec0[i][k] = EVec1[spin][i1+k].i;
      }
    }

    for (LB_AN=0; LB_AN<=FNAN[GA_AN]; LB_AN++){

      GB_AN = natn[GA_AN][LB_AN];
      Rn = ncn[GA_AN][LB_AN];
      wanB = WhatSpecies[GB_AN];
      tnoB = Spe_Total_CNO[wanB];
      Bnum = MP[GB_AN];

      l1 = atv_ijk[Rn][1];
      l2 = atv_ijk[Rn][2];
      l3 = atv_ijk[Rn][3];
      kRn = k1*(double)l1 + k2*(double)l2 + k3*(double)l3;
      si = sin(2.0*PI*kRn);
      co = cos(2.0*PI*kRn);

      /* store EVec1 to temporary arrays */

      for (j=0; j<tnoB; j++){
	j1 = (Bnum + j - 1)*n - 1;
	for (k=1; k<=MaxN; k++){
	  ReEVec1[j][k] = EVec1[spin][j1+k].r;
	  ImEVec1[j][k] = EVec1[spin][j1+k].i;
	}
      }

      for (i=0; i<tnoA; i++){
	for (j=0; j<tnoB; j++){

	  /***************************************************************
           Note that the imaginary part is zero, 
           since

           at k 
           A = (co + i si)(Re + i Im) = (co*Re - si*Im) + i (co*Im + si*Re) 
           at -k
           B = (co - i si)(Re - i Im) = (co*Re - si*Im) - i (co*Im + si*Re) 
           Thus, Re(A+B) = 2*(co*Re - si*Im)
                 Im(A+B) = 0
	  ***************************************************************/

	  d1 = 0.0;
	  d2 = 0.0;

	  for (k=1; k<=MaxN; k++){

	    ReA = ReEVec0[i][k]*ReEVec1[j][k] + ImEVec0[i][k]*ImEVec1[j][k];
	    ImA = ReEVec0[i][k]*ImEVec1[j][k] - ImEVec0[i][k]*ReEVec1[j][k];

	    d1 += ReA*windowF[k];
	    d2 += ImA*windowF[k];
	  }

	  ParDM1[p] += kw*(co*d1 - si*d2);

	  /* increment of p */
	  p++;  

	}
      }
    }
  } /* GA_AN */

  /* freeing of FermiF */
  free(windowF);

}
