/**********************************************************************
  Stress.c:
  
     Stress.c is a subroutine to calculate stress on a supercell.
     This subroutine is a modification of Force.c

  Log of Stress.c:

     150326 Kinetic and overlap terms are implemented by yshiihara.
***********************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include "openmx_common.h"
#include "force_density.h"
#include "force_projector.h"
#include "fft_grid.h"
#include "mpi.h"
#include <omp.h>
#include <fftw3.h>

#define measure_time 0

/*** subroutine */
static void Stress3();
static void Stress4();
static void Stress_core(int myid, StressPart *My_Stress_threads, int Nthrds0);
static void Stress_H0(StressPart *My_Stress_threads, int Nthrds0);
static void Stress_H1();
static void Stress_plus_U_dual(double *****CDM0, StressPart *My_Stress_threads, int Nthrds0);

static void add_stress(int rank, const char *label, const double tensor[9])
{
  for (int i=0; i<9; i++) Stress_Tensor[i] += tensor[i];
  if (rank==Host_ID && level_stdout>1){
    printf("%s\n", label);
    for (int i=0; i<3; i++){
      for (int j=0; j<3; j++) printf("%*.8f ", 16, tensor[3*i+j]);
      printf("\n");
    }
    fflush(stdout);
  }
}

static void reduce_stress(int rank, const char *label, double local[9], int enabled)
{
  double tensor[9];
  MPI_Allreduce(local, tensor, 9, MPI_DOUBLE, MPI_SUM, mpi_comm_level1);
  if (!enabled)
    for (int i=0; i<9; i++) tensor[i] = 0.0;
  add_stress(rank, label, tensor);
}

static void reduce_thread_stress(int rank, const char *label, StressPart *parts,
                                 int capacity, double scale, int enabled)
{
  double local[9] = {0};
  Sum_Thread_Stress(parts, capacity, scale, local);
  reduce_stress(rank, label, local, enabled);
}

static void projector_stress(ProjectorKind kind, ForceDensity density, int rank)
{
  double tensor[9];
  Projector_Derivatives(kind, density, tensor);
  if (kind==NONLOCAL_PROJECTOR && !F_NL_flag)
    for (int i=0; i<9; i++) tensor[i] = 0.0;
  add_stress(rank, kind==NEUTRAL_PROJECTOR ? "  Stress: projector expansion of VNA "
                                          : " Components of stress HNL: ", tensor);
}

double Stress(double *****H0,
	      double ******DS_NL,
	      double *****OLP,
	      double *****CDM,
	      double *****EDM)
{
  /*** variables **/
  int Nc,GNc,GRc,Cwan,s1,s2;
  int Mc_AN,Gc_AN,MNc,start_q_AN;
  double x,y,z,dx,dy,dz,tmp0,tmp1,tmp2;
  double xx,r2;
  double sumx,sumy,sumz,r,pref;
  int i,j,k,l,Hwan,Qwan,so;
  int h_AN,Gh_AN,q_AN,Gq_AN;
  int ian,jan,kl,spin,spinmax;
  int Mh_AN,Mq_AN,n;
  double time0;
  double dEx,dEy,dEz;
  double Cxyz[4];
  double TStime,TEtime;
  int myid;
  double Stime_atom, Etime_atom;
  /* for OpenMP */
  double stime,etime;


  /* MPI */
  MPI_Comm_rank(mpi_comm_level1,&myid);
  MPI_Barrier(mpi_comm_level1);
  dtime(&TStime);

  /* Stress */
  double dum;
  double My_Stress[9] = {0};
  double sumv1[4],sumv2[4],sumv3[4];
  double sumt1[9],sumt2[9],sumt3[9],sumt4[9],sumt5[9];
  int    Rn1,Rn2;
  double lx1,ly1,lz1,lx2,ly2,lz2,lx,ly,lz;
  
  /*allocation of array*/
  
  const int Nthrds0 = omp_get_max_threads();
  StressPart *My_Stress_threads = Thread_Stress(Nthrds0);
  ForceDensity density = Prepare_Force_Density(CDM, Constraint_NCS_switch==1, 0);
  double *****CDM0 = density.real;
  double *****iDM0 = density.imag;

  /* Initialization of Stress_Tensor */

  for (i=0; i<9; i++){
    Stress_Tensor[i] = 0.0;
  }

  /* Each stress component will be calculated below... */

  /****************************************************
                      #1 of Stress

              -\int \delta V_H drho_a/depsilon dr
                         and 
                force induced from PCC
              +\int V_XC drho_pcc/depsilon dr

  ****************************************************/

  /* begin(yshiihara) */
  {
    double aden,My_EXC;

    int spin;
    int Ng1,Ng2,Ng3,DN,BN;
    int XC_P_switch_stress;

    double **My_Stress_threads2;
    double Stress2[9];
    
    /* end(yshiihara) */
    
    if (myid==Host_ID && 0<level_stdout){
      printf("  Stress calculation #1\n");fflush(stdout);
    }

    dtime(&stime);

    Prepare_Reference_Grid(1);

    My_EXC = 0.0;
    const int XC_P_switch = 0;
    for (BN=0; BN<My_NumGridB_AB; BN++){
      aden = 2.0*ADensity_Grid_B[BN];
      tmp1 = XC_Ceperly_Alder(aden,XC_P_switch);
      My_EXC += aden*tmp1;
    }
    
    /* begin(yshiihara) */ 



    /* end(yshiihara) */
  
#pragma omp parallel shared(myid,Spe_OpenCore_flag,Spe_Atomic_PCC,Spe_VPS_RV,Spe_VPS_XV,Spe_Num_Mesh_VPS,Spe_PAO_RV,Spe_Atomic_Den,Spe_PAO_XV,Spe_Num_Mesh_PAO,time_per_atom,level_stdout,GridVol,Vxc_Grid,RefVxc_Grid,SpinP_switch,F_Vxc_flag,PCC_switch,dVHart_Grid,F_dVHart_flag,Gxyz,atv,MGridListAtom,CellListAtom,GridListAtom,GridN_Atom,WhatSpecies,M2G,Matomnum,My_Stress_threads) private(Mc_AN,Stime_atom,Etime_atom,Gc_AN,Cwan,sumx,sumy,sumz,Nc,GNc,GRc,MNc,Cxyz,x,y,z,dx,dy,dz,r,r2,tmp0,tmp1,tmp2,xx,sumt1,sumt2,sumt3,sumt4,sumt5)
    {
    

      ForceRange range = Force_Range(Matomnum);

      /* end(yshiihara)   */

      while (Next_Force_Atom(&range, &Mc_AN, &Gc_AN, &Cwan, &Stime_atom)){

	sumx = 0.0;
	sumy = 0.0;
	sumz = 0.0;
	for (i=0; i<9; i++){
	  sumt1[i]    = 0.0;
	  sumt2[i]    = 0.0;
	  sumt3[i]    = 0.0;
	  sumt4[i]    = 0.0;
	  sumt5[i]    = 0.0;
	}

	for (Nc=0; Nc<GridN_Atom[Gc_AN]; Nc++){
	
	  GNc = GridListAtom[Mc_AN][Nc]; 
	  GRc = CellListAtom[Mc_AN][Nc];
	  MNc = MGridListAtom[Mc_AN][Nc]; 
	
	  Get_Grid_XYZ(GNc,Cxyz);
	  x = Cxyz[1] + atv[GRc][1]; 
	  y = Cxyz[2] + atv[GRc][2]; 
	  z = Cxyz[3] + atv[GRc][3];

	  dx = Gxyz[Gc_AN][1] - x;
	  dy = Gxyz[Gc_AN][2] - y;
	  dz = Gxyz[Gc_AN][3] - z;
	  r2 = dx*dx + dy*dy + dz*dz;
	  r = sqrt(r2);
	  xx = 0.5*log(r2);

	  /* for empty atoms */
	  if (r<1.0e-10) r = 1.0e-10;

	  if (1.0e-14<r){

	    tmp0 = Dr_KumoF( Spe_Num_Mesh_PAO[Cwan], xx, r, 
			     Spe_PAO_XV[Cwan], Spe_PAO_RV[Cwan], Spe_Atomic_Den[Cwan]);

	    tmp1 = dVHart_Grid[MNc]*tmp0/r*F_dVHart_flag;
	    /*begin(yshiihara) */ 
	    tmp2 = KumoF( Spe_Num_Mesh_PAO[Cwan], xx, 
			  Spe_PAO_XV[Cwan], Spe_PAO_RV[Cwan], Spe_Atomic_Den[Cwan]);
	    /*end(yshiihara) */ 
	    sumx += tmp1*dx;
	    sumy += tmp1*dy;
	    sumz += tmp1*dz;
	    /* begin(yshiihara) */ 
	    sumt1[0] += tmp1*dx*dx;
	    sumt1[1] += tmp1*dy*dx;
	    sumt1[2] += tmp1*dz*dx;
	    sumt1[3] += tmp1*dx*dy;
	    sumt1[4] += tmp1*dy*dy;
	    sumt1[5] += tmp1*dz*dy;
	    sumt1[6] += tmp1*dx*dz;
	    sumt1[7] += tmp1*dy*dz;
	    sumt1[8] += tmp1*dz*dz;
	    /* end(yshiihara) */

	    /* contribution of Exc^(0) */

	    /* begin(yshiihara) */

	    if (Exc0_correction_flag==1){

	      double exc0;
	      /*exc0 = XC_Ceperly_Alder(tmp2,0)*F_Vxc_flag;*/
	      /*tmp3 = RefVxc_Grid[MNc]*tmp2*F_Vxc_flag;*/
	      /*tmp3 = tmp2*exc0;*/

	      tmp1 = RefVxc_Grid[MNc]*tmp0/r*F_Vxc_flag;
	      sumx += tmp1*dx;
	      sumy += tmp1*dy;
	      sumz += tmp1*dz;
	      sumt2[0] += tmp1*dx*dx;
	      sumt2[1] += tmp1*dy*dx;
	      sumt2[2] += tmp1*dz*dx;
	      sumt2[3] += tmp1*dx*dy;
	      sumt2[4] += tmp1*dy*dy;
	      sumt2[5] += tmp1*dz*dy;
	      sumt2[6] += tmp1*dx*dz;
	      sumt2[7] += tmp1*dy*dz;
	      sumt2[8] += tmp1*dz*dz;
	    }
	    /* end(yshiihara) */

	    /* partial core correction */
	    if (PCC_switch==1){

	      tmp0 = 0.5*F_Vxc_flag*Dr_KumoF( Spe_Num_Mesh_VPS[Cwan], xx, r, 
					      Spe_VPS_XV[Cwan], Spe_VPS_RV[Cwan], Spe_Atomic_PCC[Cwan]);

	      if (SpinP_switch==0){
		tmp2 = 2.0*Vxc_Grid[0][MNc];
	      }
	      else {
		if (Spe_OpenCore_flag[Cwan]==0){
		  tmp2 = Vxc_Grid[0][MNc] + Vxc_Grid[1][MNc];
		}
		else if (Spe_OpenCore_flag[Cwan]==1){
		  tmp2 = 2.0*Vxc_Grid[0][MNc];
		}
		else if (Spe_OpenCore_flag[Cwan]==-1){
		  tmp2 = 2.0*Vxc_Grid[1][MNc];
		}
	      }

	      tmp1 = tmp2*tmp0/r;
	      sumx -= tmp1*dx;
	      sumy -= tmp1*dy;
	      sumz -= tmp1*dz;

	      /* begin(yshiihara) */
	      sumt3[0] -= tmp1*dx*dx;
	      sumt3[1] -= tmp1*dy*dx;
	      sumt3[2] -= tmp1*dz*dx;
	      sumt3[3] -= tmp1*dx*dy;
	      sumt3[4] -= tmp1*dy*dy;
	      sumt3[5] -= tmp1*dz*dy;
	      sumt3[6] -= tmp1*dx*dz;
	      sumt3[7] -= tmp1*dy*dz;
	      sumt3[8] -= tmp1*dz*dz;
	      /* end(yshiihara) */

	      /* contribution of Exc^(0) */
  
  	      if (Exc0_correction_flag==1){

		tmp2 = 2.0*RefVxc_Grid[MNc];
		tmp1 = tmp2*tmp0/r;
		sumx += tmp1*dx;
		sumy += tmp1*dy;
		sumz += tmp1*dz;

		/* begin(yshiihara) */
		sumt4[0] += tmp1*dx*dx;
		sumt4[1] += tmp1*dy*dx;
		sumt4[2] += tmp1*dz*dx;
		sumt4[3] += tmp1*dx*dy;
		sumt4[4] += tmp1*dy*dy;
		sumt4[5] += tmp1*dz*dy;
		sumt4[6] += tmp1*dx*dz;
		sumt4[7] += tmp1*dy*dz;
		sumt4[8] += tmp1*dz*dz;
		/* end(yshiihara) */
	      }

	    }
	  }
	} /* Nc */

	/* begin(yshiihara) */

	/*
	printf(" sumt1 : \n");fflush(stdout);
	for (i = 0; i<3; i++){
	  for (j = 0; j<3; j++){
	    printf("%16.8f ", sumt1[3*i+j]);
	  }
	  printf("\n");fflush(stdout);
	}
	printf(" sumt2 : \n");fflush(stdout);
	for (i = 0; i<3; i++){
	  for (j = 0; j<3; j++){
	    printf("%16.8f ", sumt2[3*i+j]);
	  }
	  printf("\n");fflush(stdout);
	}
	printf(" sumt3 : \n");fflush(stdout);
	for (i = 0; i<3; i++){
	  for (j = 0; j<3; j++){
	    printf("%16.8f ", sumt3[3*i+j]);
	  }
	  printf("\n");fflush(stdout);
	}
	printf(" sumt4 : \n");fflush(stdout);
	for (i = 0; i<3; i++){
	  for (j = 0; j<3; j++){
	    printf("%16.8f ", sumt4[3*i+j]);
	  }
	  printf("\n");fflush(stdout);
	}
	*/

	/* end(yshiihara) */

	/* begin(yshiihara) */
	My_Stress_threads[range.id][0] -= (sumt1[0]+sumt2[0]+sumt3[0]+sumt4[0])*GridVol;
	My_Stress_threads[range.id][1] -= (sumt1[1]+sumt2[1]+sumt3[1]+sumt4[1])*GridVol;
	My_Stress_threads[range.id][2] -= (sumt1[2]+sumt2[2]+sumt3[2]+sumt4[2])*GridVol;
	My_Stress_threads[range.id][3] -= (sumt1[3]+sumt2[3]+sumt3[3]+sumt4[3])*GridVol;
	My_Stress_threads[range.id][4] -= (sumt1[4]+sumt2[4]+sumt3[4]+sumt4[4])*GridVol;
	My_Stress_threads[range.id][5] -= (sumt1[5]+sumt2[5]+sumt3[5]+sumt4[5])*GridVol;
	My_Stress_threads[range.id][6] -= (sumt1[6]+sumt2[6]+sumt3[6]+sumt4[6])*GridVol;
	My_Stress_threads[range.id][7] -= (sumt1[7]+sumt2[7]+sumt3[7]+sumt4[7])*GridVol;
	My_Stress_threads[range.id][8] -= (sumt1[8]+sumt2[8]+sumt3[8]+sumt4[8])*GridVol;
	/* end(yshiihara) */

	dtime(&Etime_atom);
	time_per_atom[Gc_AN] += Etime_atom - Stime_atom;
      
      } /* Mc_AN */

    } /* #pragma omp parallel */
  
    dtime(&etime);
    if(myid==0 && measure_time){
      printf("Time for stress#1=%18.5f\n",etime-stime);fflush(stdout);
    }
  
    /* begin(yshiihara) */
    reduce_thread_stress(myid, " Components of stress #1: ", My_Stress_threads, Nthrds0, 1.0, 1);
    
    /* end(yshiihara) */
  
    if (ESM_switch!=0){
      if (myid==Host_ID && 0<level_stdout){
	printf("yshiihara: ESM is not currently supported in Stress.c \n");fflush(stdout);
      }
    }

    /* begin(yshiihara) */ 
    /* end(yshiihara) */

    /* begin(yshiihara) */ 
  }
  /* end(yshiihara) */

  /****************************************************
   contraction

   H0
   OLP
  ****************************************************/

  MPI_Barrier(mpi_comm_level1);
  
  if ( Hub_U_switch==1 && Hub_U_occupation==1 ){
    if (myid==Host_ID && 0<level_stdout){
      printf(" LDA+U is not currently supported in Stress.c \n");fflush(stdout);
    }
  }
  Prepare_Force_Overlap(H0, OLP);

  MPI_Barrier(mpi_comm_level1);

  /* begin(yshiihara) */
  /* yshiihara: calculation on Lebedev grid performed in Total_energy.c */
  /********************************************************
    calculation of Exc^(0) and its contribution 
    to forces on the fine mesh
 
    Note that there is no stress coming from volume term.
  ********************************************************/

  if (Exc0_correction_flag==1){

    double **Leb_Grid_XYZW;

    Leb_Grid_XYZW = (double**)malloc(sizeof(double*)*Num_Leb_Grid); 
    for (i=0; i<Num_Leb_Grid; i++){
      Leb_Grid_XYZW[i] = (double*)malloc(sizeof(double)*4);
    }

    Set_Lebedev_Grid(Num_Leb_Grid,Leb_Grid_XYZW);


    /* initialize the temporal array storing the force contribution */

    for (Gc_AN=1; Gc_AN<=atomnum; Gc_AN++){
      Gxyz[Gc_AN][41] = 0.0;
      Gxyz[Gc_AN][42] = 0.0;
      Gxyz[Gc_AN][43] = 0.0;
    }

    /* begin(yshiihara) */
    {

      double exc0,vxc0,rs,sum,sumr,sumt,re,Sr,Dr,sumtx,sumty,sumtz,den,den0,gden0,w;
      double x0,y0,z0,x1,y1,z1,dx1,dy1,dz1,r1;
      double *My_sumr;
      int Nloop,Rn,ir,ia;

      /* start calc. */


      rs = 0.0;
      sum = 0.0;

      for (Mc_AN=1; Mc_AN<=Matomnum; Mc_AN++){

	Gc_AN = M2G[Mc_AN];
	Cwan = WhatSpecies[Gc_AN];
	re = Spe_Atom_Cut1[Cwan];
	Sr = re + rs;
	Dr = re - rs;

	/* allocation of arrays */

	double *My_sumr = Force_Zeros(Nthrds0, sizeof(*My_sumr));
        const size_t neighbors = (size_t)FNAN[Gc_AN]+1;
        double (*gradient)[3] = Force_Zeros(Nthrds0, neighbors*sizeof(*gradient));
	
#pragma omp parallel shared(Leb_Grid_XYZW,Num_Leb_Grid,Spe_Atomic_Den2,Spe_PAO_XV,Spe_Num_Mesh_PAO,My_sumr,gradient,neighbors,My_Stress,My_Stress_threads,Dr,Sr,CoarseGL_Abscissae,CoarseGL_Weight,Gxyz,Gc_AN,FNAN,natn,ncn,WhatSpecies,atv,F_Vxc_flag,Cwan,PCC_switch) private(ir,ia,r,w,sumt,sumtx,sumty,sumtz,x,x0,y0,z0,h_AN,Gh_AN,Rn,Hwan,x1,y1,z1,dx,dy,dz,r1,den,den0,gden0,dx1,dy1,dz1,exc0,vxc0,sumt1)
	{

	  double dx2,dy2,dz2;
	  double *gx,*gy,*gz,dexc0;
	  double *sum_gx,*sum_gy,*sum_gz;

	  gx = (double*)malloc(sizeof(double)*(FNAN[Gc_AN]+1));
	  gy = (double*)malloc(sizeof(double)*(FNAN[Gc_AN]+1));
	  gz = (double*)malloc(sizeof(double)*(FNAN[Gc_AN]+1));
	  sum_gx = (double*)malloc(sizeof(double)*(FNAN[Gc_AN]+1));
	  sum_gy = (double*)malloc(sizeof(double)*(FNAN[Gc_AN]+1));
	  sum_gz = (double*)malloc(sizeof(double)*(FNAN[Gc_AN]+1));


	  ForceRange range = Force_Range(CoarseGL_Mesh);

	  for (ir=(int)range.begin; ir<(int)range.end; ir++){

	    r = 0.50*(Dr*CoarseGL_Abscissae[ir] + Sr);
	    sumt  = 0.0; 

	    for (i=0; i<(FNAN[Gc_AN]+1); i++){
	      sum_gx[i] = 0.0;
	      sum_gy[i] = 0.0;
	      sum_gz[i] = 0.0;
	    }

	    for (i=0; i<9; i++) sumt1[i] = 0.0;

	    for (ia=0; ia<Num_Leb_Grid; ia++){

	      x0 = r*Leb_Grid_XYZW[ia][0] + Gxyz[Gc_AN][1];
	      y0 = r*Leb_Grid_XYZW[ia][1] + Gxyz[Gc_AN][2];
	      z0 = r*Leb_Grid_XYZW[ia][2] + Gxyz[Gc_AN][3];

	      /* calculate rho_atom + rho_pcc */ 

	      den = 0.0;

	      for (h_AN=0; h_AN<=FNAN[Gc_AN]; h_AN++){

		Gh_AN = natn[Gc_AN][h_AN];
		Rn = ncn[Gc_AN][h_AN]; 
		Hwan = WhatSpecies[Gh_AN];

		x1 = Gxyz[Gh_AN][1] + atv[Rn][1];
		y1 = Gxyz[Gh_AN][2] + atv[Rn][2];
		z1 = Gxyz[Gh_AN][3] + atv[Rn][3];
            
		dx = x1 - x0;
		dy = y1 - y0;
		dz = z1 - z0;

		x = 0.5*log(dx*dx + dy*dy + dz*dz);

		/* calculate density */

		den += KumoF( Spe_Num_Mesh_PAO[Hwan], x, 
			      Spe_PAO_XV[Hwan], Spe_PAO_RV[Hwan], Spe_Atomic_Den2[Hwan])*F_Vxc_flag;

		if (h_AN==0) den0 = den;

		/* calculate gradient of density */

		if (h_AN!=0){
		  r1 = sqrt(dx*dx + dy*dy + dz*dz);
		  gden0 = Dr_KumoF( Spe_Num_Mesh_PAO[Hwan], x, r1, 
				    Spe_PAO_XV[Hwan], Spe_PAO_RV[Hwan], Spe_Atomic_Den2[Hwan])*F_Vxc_flag;

		  gx[h_AN] = gden0/r1*dx;
		  gy[h_AN] = gden0/r1*dy;
		  gz[h_AN] = gden0/r1*dz;
		}

	      } /* h_AN */

	      /* calculate the CA-LDA exchange-correlation energy density */
	      exc0 = XC_Ceperly_Alder(den,0);

	      /* calculate the CA-LDA exchange-correlation potential */
	      dexc0 = XC_Ceperly_Alder(den,3);

	      /* Lebedev quadrature */

	      w = Leb_Grid_XYZW[ia][3];
	      sumt += w*den0*exc0;

	      for (h_AN=1; h_AN<=FNAN[Gc_AN]; h_AN++){
              
		dx1 = w*den0*dexc0*gx[h_AN]; 
		dy1 = w*den0*dexc0*gy[h_AN]; 
		dz1 = w*den0*dexc0*gz[h_AN]; 

		sum_gx[h_AN] += dx1;
		sum_gy[h_AN] += dy1;
		sum_gz[h_AN] += dz1;

		Gh_AN = natn[Gc_AN][h_AN];
		Rn = ncn[Gc_AN][h_AN]; 
              
		dx2 = Gxyz[Gh_AN][1] + atv[Rn][1] - Gxyz[Gc_AN][1];
		dy2 = Gxyz[Gh_AN][2] + atv[Rn][2] - Gxyz[Gc_AN][2];
		dz2 = Gxyz[Gh_AN][3] + atv[Rn][3] - Gxyz[Gc_AN][3];

		sumt1[0] += dx1*dx2;
		sumt1[1] += dx1*dy2;
		sumt1[2] += dx1*dz2;
		sumt1[3] += dy1*dx2;
		sumt1[4] += dy1*dy2;
		sumt1[5] += dy1*dz2;
		sumt1[6] += dz1*dx2;
		sumt1[7] += dz1*dy2;
		sumt1[8] += dz1*dz2;

	      } /* h_AN */

	    } /* ia */

	    /* r for Gauss-Legendre quadrature */

	    w = r*r*CoarseGL_Weight[ir]; 
	    My_sumr[range.id]  += w*sumt;

	    for (h_AN=1; h_AN<=FNAN[Gc_AN]; h_AN++){
	      gradient[range.id*neighbors+h_AN][0] += w*sum_gx[h_AN];
	      gradient[range.id*neighbors+h_AN][1] += w*sum_gy[h_AN];
	      gradient[range.id*neighbors+h_AN][2] += w*sum_gz[h_AN];
	    }

	    for(i=0; i<9; i++){
	      My_Stress_threads[range.id][i] += w*sumt1[i];
	    }

	  } /* ir */

	  free(gx);
	  free(gy);
	  free(gz);
	  free(sum_gx);
	  free(sum_gy);
	  free(sum_gz);

	} /* #pragma omp */

	sumr = 0.0;
	for (Nloop=0; Nloop<Nthrds0; Nloop++){
	  sumr += My_sumr[Nloop];
	}
	sum += 2.0*PI*Dr*sumr;

	/* add force */

	for (h_AN=1; h_AN<=FNAN[Gc_AN]; h_AN++){

	  double sumrx,sumry,sumrz;

	  sumrx = 0.0;
	  sumry = 0.0;
	  sumrz = 0.0;
	  for (Nloop=0; Nloop<Nthrds0; Nloop++){
	    sumrx += gradient[Nloop*neighbors+h_AN][0];
	    sumry += gradient[Nloop*neighbors+h_AN][1];
	    sumrz += gradient[Nloop*neighbors+h_AN][2];
	  }

	  Gh_AN = natn[Gc_AN][h_AN];

	  Gxyz[Gh_AN][41] += 2.0*PI*Dr*sumrx;
	  Gxyz[Gh_AN][42] += 2.0*PI*Dr*sumry;
	  Gxyz[Gh_AN][43] += 2.0*PI*Dr*sumrz;

	  Gxyz[Gc_AN][41] -= 2.0*PI*Dr*sumrx;
	  Gxyz[Gc_AN][42] -= 2.0*PI*Dr*sumry;
	  Gxyz[Gc_AN][43] -= 2.0*PI*Dr*sumrz;
	}

	/* add stress */
      
	Sum_Thread_Stress(My_Stress_threads, Nthrds0, 2.0*PI*Dr, My_Stress);

	/* freeing of arrays */

	free(My_sumr);
        free(gradient);
	
      } /* Mc_AN */

      /****************************************************
                       MPI, My_Stress
      ****************************************************/

      reduce_stress(myid, " Components of stress (Lebedev): ", My_Stress, 1);

    }
    /* end(yshiihara) */

    for (i=0; i<Num_Leb_Grid; i++){
      free(Leb_Grid_XYZW[i]);
    }
    free(Leb_Grid_XYZW);

  } /* end of if (Exc0_correction_flag==1) */

  /****************************************************
                      #2 of Stress

                    kinetic operator 
  ****************************************************/

  dtime(&stime);

  if (myid==Host_ID && 0<level_stdout){
    printf("  Stress calculation #2\n");fflush(stdout);
  }
  

  /* begin(yshiihara) */ 
  /* end(yshiihara) */
  
  Kinetic_Derivatives(H0, OLP, density, My_Stress_threads, myid);
  reduce_thread_stress(myid, " Kinetic components of stress : ", My_Stress_threads, Nthrds0, 1.0, 1);

  dtime(&etime);
  if(myid==0 && measure_time){
    printf("Time for stress#2=%18.5f\n",etime-stime);fflush(stdout);
  }

  /* begin(yshiihara) */ 
  /* end(yshiihara) */

 /****************************************************
                      #3 of Stress

               dn/depsilon * (VNA + dVH + Vxc)
            or 
               dn/depsilon * (dVH + Vxc)
  ****************************************************/

  dtime(&stime);
  
  if (myid==Host_ID && 0<level_stdout){
    printf("  Stress calculation #3\n");fflush(stdout);
  }

  Stress3();

  dtime(&etime);
  if(myid==0 && measure_time){
    printf("Time for Stress#3=%18.5f\n",etime-stime);fflush(stdout);
  } 

  /****************************************************
                    #4 of Stress

       Stress4:   n * dVNA/epsilon
       Stress4B:  from separable VNA projectors
  ****************************************************/

  dtime(&stime);

  if (myid==Host_ID && 0<level_stdout){
    printf("  Stress calculation #4\n");fflush(stdout);
  }

  if (ProExpn_VNA==0 && F_VNA_flag==1){
    Stress4();
  }
  else if (ProExpn_VNA==1 && F_VNA_flag==1){
    projector_stress(NEUTRAL_PROJECTOR, density, myid);
  }

  dtime(&etime);
  if(myid==0 && measure_time){
    printf("Time for Stress#4=%18.5f\n",etime-stime);fflush(stdout);
  } 

  /****************************************************
                      #5 of Stress

               Contribution from overlap
  ****************************************************/

  dtime(&stime);

  if (myid==Host_ID && 0<level_stdout){
    printf("  Stress calculation #5\n");fflush(stdout);
  }

  /* begin(yshiihara) */


  /* end(yshiihara) */

  Overlap_Derivatives(OLP, EDM, NULL, NULL, NULL, My_Stress_threads);
  reduce_thread_stress(myid, " Overlap components of stress : ", My_Stress_threads, Nthrds0, 1.0, 1);

  dtime(&etime);
  if(myid==0 && measure_time){
    printf("Time for Stress#5=%18.5f\n",etime-stime);fflush(stdout);
  } 

  /* begin(yshiihara) */ 
  /* end(yshiihara) */

  /****************************************************
            Stress from non-local potentials 
  ****************************************************/

  projector_stress(NONLOCAL_PROJECTOR, density, myid);

  /* begin(yshiihara) */
  /****************************************************
              Stress for hartree term H1
  ****************************************************/

  dtime(&stime);
  
  Stress_H1();

  dtime(&etime);
  if(myid==0 && measure_time){
    printf("Time for Stress(H1)=%18.5f\n",etime-stime);fflush(stdout);
  }
  
  /* end(yshiihara) */

  /* begin(yshiihara) */
  /****************************************************
               core-core repulsion Stress
  ****************************************************/
  dtime(&stime);
  
  Stress_core(myid, My_Stress_threads, Nthrds0);

  dtime(&etime);
  if(myid==0 && measure_time){
    printf("Time for Stress(core)=%18.5f\n",etime-stime);fflush(stdout);
  }
  dtime(&stime);
  
  Stress_H0(My_Stress_threads, Nthrds0);

  dtime(&etime);
  if(myid==0 && measure_time){
    printf("Time for Stress(H0)=%18.5f\n",etime-stime);fflush(stdout);
  }
  /* end(yshiihara) */

  /****************************************************
                       DFT+U 
  ****************************************************/

  if (Hub_U_switch==1){
    if (Hub_U_occupation==2) Stress_plus_U_dual(CDM0, My_Stress_threads, Nthrds0); /* dual */
  }

  /****************************************************
          contribution of enthalpy term pV

      1 [GPa] = 0.3398827*0.0001 [Hartree/Bohr^3]
  ****************************************************/

  if ( MD_switch==17 || MD_switch==18){
    double coe = 0.3398827*0.0001;
    Stress_Tensor[0] += MD_applied_pressure*coe*Cell_Volume*(double)MD_applied_pressure_flag[0];
    Stress_Tensor[4] += MD_applied_pressure*coe*Cell_Volume*(double)MD_applied_pressure_flag[1];
    Stress_Tensor[8] += MD_applied_pressure*coe*Cell_Volume*(double)MD_applied_pressure_flag[2];

    UpV = MD_applied_pressure*coe*Cell_Volume;
  }

  /* Shutting down this subroutine */
  
  /* freeing of array */
  Free_Force_Density(density);
  free(My_Stress_threads);

  /* for time */

  MPI_Barrier(mpi_comm_level1);
  dtime(&TEtime);
  time0 = TEtime - TStime;

  return time0;
}



void Stress3()
{
  /****************************************************
  	#3 of Stress
 
	dn/depsilon * (VNA + dVH + Vxc)
	or
	dn/depsilon * (dVH + Vxc)
  ****************************************************/
  /* for OpenMP */

  /* MPI */
  int numprocs, myid;
  MPI_Comm_size(mpi_comm_level1, &numprocs);
  MPI_Comm_rank(mpi_comm_level1, &myid);

  /* begin(yshiihara) */
  int spin;
  int Ng1, Ng2, Ng3, DN, BN;
  int XC_P_switch_stress;

  /* Stress */	
  double My_Stress[9] = {0};

  {
    int i;
    for (i = 0; i<9; i++) {
    }
  }

  Integrate_Grid_Gradient(myid, My_Stress, measure_time);

  reduce_stress(myid, " Stress #3 : ", My_Stress, 1);

  /* end(yshiihara)   */

  /**********************************************************
     In case of GGA, a stress term coming from
     dfxc/d|\nabra n| *|d|\nabra n|/d\nabra n * \nabra n
     is added.
  **********************************************************/

  /* for GGA stress */
  if (XC_switch == 4) {

    int i, j, k, n, spinmax;
    double My_Stress2[2][9], Stress2[2][9];
    double ***Axc_D;
    double ***Axc_B;
    double ***dDen_D;
    double ***dDen_B;

    /* allocation of arrays */

    Axc_D = (double***)malloc(sizeof(double**) * 2);
    for (spin = 0; spin <= 1; spin++) {
      Axc_D[spin] = (double**)malloc(sizeof(double*) * 3);
      for (i = 0; i<3; i++) {
	Axc_D[spin][i] = (double*)malloc(sizeof(double)*My_NumGridD);
      }
    }

    Axc_B = (double***)malloc(sizeof(double**) * 2);
    for (spin = 0; spin <= 1; spin++) {
      Axc_B[spin] = (double**)malloc(sizeof(double*) * 3);
      for (i = 0; i<3; i++) {
	Axc_B[spin][i] = (double*)malloc(sizeof(double)*My_NumGridB_AB);
      }
    }

    dDen_D = (double***)malloc(sizeof(double**) * 2);
    for (spin = 0; spin <= 1; spin++) {
      dDen_D[spin] = (double**)malloc(sizeof(double*) * 3);
      for (i = 0; i<3; i++) {
	dDen_D[spin][i] = (double*)malloc(sizeof(double)*My_NumGridD);
      }
    }

    dDen_B = (double***)malloc(sizeof(double**) * 2);
    for (spin = 0; spin <= 1; spin++) {
      dDen_B[spin] = (double**)malloc(sizeof(double*) * 3);
      for (i = 0; i<3; i++) {
	dDen_B[spin][i] = (double*)malloc(sizeof(double)*My_NumGridB_AB);
      }
    }

    XC_P_switch_stress = 3;
    /* first argument in Set_XC_Grid was added by S.Ryee */
    Set_XC_Grid(2,XC_P_switch_stress, XC_switch,
		Density_Grid_D[0], Density_Grid_D[1],
		Density_Grid_D[2], Density_Grid_D[3],
		NULL, NULL, NULL, NULL,
		Axc_D, dDen_D);

    /* change data structure: D -> B -> C */

    for (spin = 0; spin <= 1; spin++) {
      Ng1 = Max_Grid_Index_D[1] - Min_Grid_Index_D[1] + 1;
      Ng2 = Max_Grid_Index_D[2] - Min_Grid_Index_D[2] + 1;
      Ng3 = Max_Grid_Index_D[3] - Min_Grid_Index_D[3] + 1;

      for (n = 0; n<Num_Rcv_Grid_B2D[myid]; n++) {
	DN = Index_Rcv_Grid_B2D[myid][n];
	BN = Index_Snd_Grid_B2D[myid][n];

	i = DN / (Ng2*Ng3);
	j = (DN - i*Ng2*Ng3) / Ng3;
	k = DN - i*Ng2*Ng3 - j*Ng3;

	if (!(i <= 1 || (Ng1 - 2) <= i || j <= 1 || (Ng2 - 2) <= j || k <= 1 || (Ng3 - 2) <= k)) {

	  Axc_B[spin][0][BN] = Axc_D[spin][0][DN];
	  Axc_B[spin][1][BN] = Axc_D[spin][1][DN];
	  Axc_B[spin][2][BN] = Axc_D[spin][2][DN];

	  dDen_B[spin][0][BN] = dDen_D[spin][0][DN];
	  dDen_B[spin][1][BN] = dDen_D[spin][1][DN];
	  dDen_B[spin][2][BN] = dDen_D[spin][2][DN];
	}
      }
    }

    /* loop for BN */

    if (SpinP_switch == 0) spinmax = 0;
    else if (SpinP_switch == 1) spinmax = 1;
    else if (SpinP_switch == 3) spinmax = 1;

    for (spin = 0; spin <= spinmax; spin++) {

      for (i = 0; i<9; i++) My_Stress2[spin][i] = 0.0;

      for (BN = 0; BN<My_NumGridB_AB; BN++) {
	My_Stress2[spin][0] -= dDen_B[spin][0][BN] * Axc_B[spin][0][BN];
	My_Stress2[spin][1] -= dDen_B[spin][0][BN] * Axc_B[spin][1][BN];
	My_Stress2[spin][2] -= dDen_B[spin][0][BN] * Axc_B[spin][2][BN];
	My_Stress2[spin][3] -= dDen_B[spin][1][BN] * Axc_B[spin][0][BN];
	My_Stress2[spin][4] -= dDen_B[spin][1][BN] * Axc_B[spin][1][BN];
	My_Stress2[spin][5] -= dDen_B[spin][1][BN] * Axc_B[spin][2][BN];
	My_Stress2[spin][6] -= dDen_B[spin][2][BN] * Axc_B[spin][0][BN];
	My_Stress2[spin][7] -= dDen_B[spin][2][BN] * Axc_B[spin][1][BN];
	My_Stress2[spin][8] -= dDen_B[spin][2][BN] * Axc_B[spin][2][BN];
      }

      MPI_Allreduce(&My_Stress2[spin][0], &Stress2[spin][0], 9, MPI_DOUBLE, MPI_SUM, mpi_comm_level1);

      for (i = 0; i<9; i++) Stress2[spin][i] = Stress2[spin][i] * GridVol;

    } /*spin */

    if (SpinP_switch == 0) {
      for (i = 0; i<9; i++) Stress2[1][i] = Stress2[0][i];
    }

    /* add the GGA term in #3 of stress to Stress_Tensor */
    {
      int i;
      for (i = 0; i<9; i++) {
	Stress_Tensor[i] += Stress2[0][i] + Stress2[1][i];
      }
    }

    /* show the GGA term in #3 of stress */

    if (XC_switch == 4 && myid == Host_ID && 1<level_stdout) {
      printf(" Stress #3 (GGA term) : \n"); fflush(stdout);
      int i, j;
      for (i = 0; i<3; i++) {
	for (j = 0; j<3; j++) {
	  printf("%16.8f ", Stress2[0][3 * i + j] + Stress2[1][3 * i + j]);
	}
	printf("\n"); fflush(stdout);
      }
    }

    /* freeing of arrays */

    for (spin = 0; spin <= 1; spin++) {
      for (i = 0; i<3; i++) {
	free(Axc_D[spin][i]);
      }
      free(Axc_D[spin]);
    }
    free(Axc_D);

    for (spin = 0; spin <= 1; spin++) {
      for (i = 0; i<3; i++) {
	free(Axc_B[spin][i]);
      }
      free(Axc_B[spin]);
    }
    free(Axc_B);

    for (spin = 0; spin <= 1; spin++) {
      for (i = 0; i<3; i++) {
	free(dDen_D[spin][i]);
      }
      free(dDen_D[spin]);
    }
    free(dDen_D);

    for (spin = 0; spin <= 1; spin++) {
      for (i = 0; i<3; i++) {
	free(dDen_B[spin][i]);
      }
      free(dDen_B[spin]);
    }
    free(dDen_B);

  } /* if (XC_switch==4) */

  /* end(yshiihara) */
}


      
      


void Stress4()
{
  /****************************************************
                      #4 of Stress

                      n * dVNA/depsilon
  ****************************************************/

  int Mc_AN,Gc_AN,Cwan,Hwan,NO0,NO1;
  int i,j,k,Nc,Nh,GNc,GRc,MNc;
  int h_AN,Gh_AN,Mh_AN,Rnh,spin,Nog;
  double sum,tmp0,r,dx,dy,dz;
  double dvx,dvy,dvz;
  double sumx,sumy,sumz;
  double x,y,z,den;
  double Cxyz[4];

  /* begin(yshiihara) */
  int numprocs,myid;
  /* Stress */
  double My_Stress[9] = {0};
  double sumt[9];

  {
    int i;
    for(i=0; i<9; i++) {
      sumt[i]      = 0.0;
    }
  }

  MPI_Comm_size(mpi_comm_level1,&numprocs);
  MPI_Comm_rank(mpi_comm_level1,&myid);
  MPI_Barrier(mpi_comm_level1);
  /* begin(yshiihara) */
    
  /**********************************************************
              main loop for calculation of Stress #4
  **********************************************************/

  for (Mc_AN=1; Mc_AN<=Matomnum; Mc_AN++){
    
    Gc_AN = M2G[Mc_AN];
    Cwan = WhatSpecies[Gc_AN];
    NO0 = Spe_Total_CNO[Cwan];

    /***********************************
                 summation 
    ***********************************/

    sumx = 0.0;
    sumy = 0.0;
    sumz = 0.0;
    /* begin(yshiihara) */
    for(i=0; i<9; i++){
      sumt[i] = 0.0;
    }
    /* begin(yshiihara) */

    for (Nc=0; Nc<GridN_Atom[Gc_AN]; Nc++){

      GNc = GridListAtom[Mc_AN][Nc]; 
      GRc = CellListAtom[Mc_AN][Nc];
      MNc = MGridListAtom[Mc_AN][Nc];

      Get_Grid_XYZ(GNc,Cxyz);
      x = Cxyz[1] + atv[GRc][1];
      y = Cxyz[2] + atv[GRc][2];
      z = Cxyz[3] + atv[GRc][3];
      dx = Gxyz[Gc_AN][1] - x;
      dy = Gxyz[Gc_AN][2] - y;
      dz = Gxyz[Gc_AN][3] - z;
      r = sqrt(dx*dx + dy*dy + dz*dz);

         /* for empty atoms or finite elemens basis */
      if (r<1.0e-10) r = 1.0e-10;

      if (1.0e-14<r){
        tmp0 = Dr_VNAF(Cwan,r);
        dvx = tmp0*dx/r;
        dvy = tmp0*dy/r;
        dvz = tmp0*dz/r;
      }
      else{
        dvx = 0.0;
        dvy = 0.0;
        dvz = 0.0;
      }

      den = Density_Grid[0][MNc] + Density_Grid[1][MNc];
      sumx += den*dvx;
      sumy += den*dvy;
      sumz += den*dvz;
      /* begin(yshiihara) */
      sumt[0] += den*dvx*dx;
      sumt[1] += den*dvy*dx;
      sumt[2] += den*dvz*dx;
      sumt[3] += den*dvx*dy;
      sumt[4] += den*dvy*dy;
      sumt[5] += den*dvz*dy;
      sumt[6] += den*dvx*dz;
      sumt[7] += den*dvy*dz;
      sumt[8] += den*dvz*dz;
      /* end(yshiihara) */
    }

    /* begin(yshiihara) */
    for(j=0; j<9; j++){
      My_Stress[j] += sumt[j]*GridVol*(double)F_VNA_flag;
    }
    /* end(yshiihara) */
    
  }

  /* begin(yshiihara) */
  reduce_stress(myid, "  Stress#4 : ", My_Stress, 1);
  /* end(yshiihara) */

}



void Stress_core(int myid, StressPart *My_Stress_threads, int Nthrds0)
{
  /****************************************************
                       Ecore
  ****************************************************/

  int Mc_AN,Gc_AN,Cwan,Rn,h_AN,Gh_AN,Hwan;
  int i,spin,spinmax;
  double My_Ecore,Ecore,Zc,Zh,dum,dum2;
  double *My_Ecore_threads;
  double TmpEcore,dEx,dEy,dEz,r,lx,ly,lz;
  double Stime_atom,Etime_atom;
  /* for OpenMP */
  int Nloop;

  /* begin(yshiihara) */
  /* Stress */
  int j;
  double      sumt[9];
  {
    int i;
    for(i=0; i<9; i++) {
      sumt[i]      = 0.0;
    }
  }
  /* end(yshiihara) */

#pragma omp parallel shared(level_stdout,time_per_atom,atv,Gxyz,Dis,ncn,natn,FNAN,Spe_Core_Charge,WhatSpecies,M2G,Matomnum,My_Ecore_threads,DecEscc,My_Stress_threads) private(Mc_AN,Stime_atom,Gc_AN,Cwan,Zc,dEx,dEy,dEz,h_AN,Gh_AN,Rn,Hwan,Zh,r,lx,ly,lz,dum,dum2,Etime_atom,TmpEcore,i,j,sumt)
  {
    /* end(yshiihara) */


    ForceRange range = Force_Range(Matomnum);

    while (Next_Force_Atom(&range, &Mc_AN, &Gc_AN, &Cwan, &Stime_atom)){
      Zc = Spe_Core_Charge[Cwan];
      dEx = 0.0;
      dEy = 0.0;
      dEz = 0.0;
      TmpEcore = 0.0;
      for (i=0; i<9; i++){
	sumt[i] = 0.0;
      }

      for (h_AN=1; h_AN<=FNAN[Gc_AN]; h_AN++){

	Gh_AN = natn[Gc_AN][h_AN];
	Rn = ncn[Gc_AN][h_AN];
	Hwan = WhatSpecies[Gh_AN];
	Zh = Spe_Core_Charge[Hwan];
	r = Dis[Gc_AN][h_AN];

	/* for empty atoms or finite elemens basis */
	if (r<1.0e-10) r = 1.0e-10;

	lx = (Gxyz[Gc_AN][1] - Gxyz[Gh_AN][1] - atv[Rn][1])/r;
	ly = (Gxyz[Gc_AN][2] - Gxyz[Gh_AN][2] - atv[Rn][2])/r;
	lz = (Gxyz[Gc_AN][3] - Gxyz[Gh_AN][3] - atv[Rn][3])/r;
	dum = Zc*Zh/r;
	dum2 = dum/r;
        TmpEcore += dum;
	dEx = dEx - lx*dum2;
	dEy = dEy - ly*dum2;
	dEz = dEz - lz*dum2;
        /*begin(yshiihara) */
	sumt[0] -= (Gxyz[Gc_AN][1] - Gxyz[Gh_AN][1] - atv[Rn][1])*lx*dum2;
	sumt[1] -= (Gxyz[Gc_AN][1] - Gxyz[Gh_AN][1] - atv[Rn][1])*ly*dum2;
	sumt[2] -= (Gxyz[Gc_AN][1] - Gxyz[Gh_AN][1] - atv[Rn][1])*lz*dum2;
	sumt[3] -= (Gxyz[Gc_AN][2] - Gxyz[Gh_AN][2] - atv[Rn][2])*lx*dum2;
	sumt[4] -= (Gxyz[Gc_AN][2] - Gxyz[Gh_AN][2] - atv[Rn][2])*ly*dum2;
	sumt[5] -= (Gxyz[Gc_AN][2] - Gxyz[Gh_AN][2] - atv[Rn][2])*lz*dum2;
	sumt[6] -= (Gxyz[Gc_AN][3] - Gxyz[Gh_AN][3] - atv[Rn][3])*lx*dum2;
	sumt[7] -= (Gxyz[Gc_AN][3] - Gxyz[Gh_AN][3] - atv[Rn][3])*ly*dum2;
	sumt[8] -= (Gxyz[Gc_AN][3] - Gxyz[Gh_AN][3] - atv[Rn][3])*lz*dum2;
	/* end(yshiihara) */

      } /* h_AN */

      /****************************************************
                        #6 of force
         Contribution from the core-core repulsions
      ****************************************************/
      /*begin(yshiihara) */
      for (i=0; i<9; i++){
	My_Stress_threads[range.id][i] += sumt[i];
      }
      /*end(yshiihara) */

      dtime(&Etime_atom);
      time_per_atom[Gc_AN] += Etime_atom - Stime_atom;
    }

  } /* #pragma omp parallel */

  reduce_thread_stress(myid, " Components of stress (Core-core): ", My_Stress_threads, Nthrds0, 0.5, 1);

  /* end(yshiihara) */

  /* freeing of array */

  /* begin(yshiihara) */
  /* free(My_Ecore_threads); */
  /* end(yshiihara) */
}




void Stress_H0(StressPart *My_Stress_threads, int Nthrds0)
{
  /****************************************************
              EH0 = -1/2\int n^a(r) V^a_H dr
  ****************************************************/

  int Mc_AN,Gc_AN,h_AN,Gh_AN,num,gnum,i;
  int wan,wan1,wan2,Nd,n1,n2,n3,spin,spinmax;
  double bc,dx,x,y,z,r1,r2,rho0,xx;
  double Scale_Grid_Ecut,TmpEH0;
  double EH0ij[4],My_EH0,EH0,tmp0;
  double *g0;
  double dEx,dEy,dEz,Dx,Sx;
  double Z1,Z2,factor;
  double My_dEx,My_dEy,My_dEz;
  int numprocs,myid,ID;
  double stime,etime;
  double Stime_atom, Etime_atom;
  /* for OpenMP */
  int Nloop;
  /* begin(yshiihara) */
  /*double *My_EH0_threads;*/
  /* Stress */
  int j;
  double      sumt[9];
  int    Rn;
  double lx,ly,lz;

  int MD_iter;

  /* end(yshiihara) */

  /* MPI */
  MPI_Comm_size(mpi_comm_level1,&numprocs);
  MPI_Comm_rank(mpi_comm_level1,&myid);

  /****************************************************
             Set of atomic density on grids
  ****************************************************/

  /*(yshiihara) Following part can be neglected because it must be already performed in Total_Energy.c. */
  MD_iter = 1;
  if (MD_iter==1){

    dtime(&stime);

    Scale_Grid_Ecut = 16.0*600.0;

    /* estimate the size of an array g0 */

    Max_Nd = 0;
    for (wan=0; wan<SpeciesNum; wan++){
      Spe_Spe2Ban[wan] = wan;
      bc = Spe_Atom_Cut1[wan];
      dx = PI/sqrt(Scale_Grid_Ecut);
      Nd = 2*(int)(bc/dx) + 1;
      if (Max_Nd<Nd) Max_Nd = Nd;
    }

    /* estimate sizes of arrays GridX,Y,Z_EH0, Arho_EH0, and Wt_EH0 */

    Max_TGN_EH0 = 0;
    for (wan=0; wan<SpeciesNum; wan++){

      Spe_Spe2Ban[wan] = wan;
      bc = Spe_Atom_Cut1[wan];
      dx = PI/sqrt(Scale_Grid_Ecut);

      Nd = 2*(int)(bc/dx) + 1;
      dx = 2.0*bc/(double)(Nd-1);
      gnum = Nd*CoarseGL_Mesh;

      if (Max_TGN_EH0<gnum) Max_TGN_EH0 = gnum;

      if (2<=level_stdout){
        printf("<Calc_EH0> A spe=%2d 1D-grids=%2d 3D-grids=%2d\n",wan,Nd,gnum);fflush(stdout);
      }
    }

    /* estimate sizes of arrays GridX,Y,Z_EH0, Arho_EH0, and Wt_EH0 */

    Max_TGN_EH0 = 0;
    for (wan=0; wan<SpeciesNum; wan++){

      Spe_Spe2Ban[wan] = wan;
      bc = Spe_Atom_Cut1[wan];
      dx = PI/sqrt(Scale_Grid_Ecut);

      Nd = 2*(int)(bc/dx) + 1;
      dx = 2.0*bc/(double)(Nd-1);
      gnum = Nd*CoarseGL_Mesh;

      if (Max_TGN_EH0<gnum) Max_TGN_EH0 = gnum;

      if (2<=level_stdout){
        printf("<Calc_EH0> A spe=%2d 1D-grids=%2d 3D-grids=%2d\n",wan,Nd,gnum);fflush(stdout);
      }
    }
    /* allocation of arrays GridX,Y,Z_EH0, Arho_EH0, and Wt_EH0 */

    Max_TGN_EH0 += 10;
    Allocate_Arrays(4);

    /* calculate GridX,Y,Z_EH0 and Wt_EH0 */

#pragma omp parallel shared(Spe_Num_Mesh_PAO,Spe_PAO_XV,Spe_Atomic_Den,Max_Nd,level_stdout,TGN_EH0,Wt_EH0,Arho_EH0,GridZ_EH0,GridY_EH0,GridX_EH0,Scale_Grid_Ecut,Spe_Atom_Cut1,dv_EH0,Spe_Spe2Ban,SpeciesNum,CoarseGL_Abscissae,CoarseGL_Weight) private(wan,bc,dx,Nd,gnum,n1,n2,n3,x,y,z,tmp0,r1,rho0,g0,Sx,Dx,xx)
    {

      /* allocation of arrays g0 */

      g0 = (double*)malloc(sizeof(double)*Max_Nd);


      ForceRange range = Force_Range(SpeciesNum);

      for (wan=(int)range.begin; wan<(int)range.end; wan++){

        Spe_Spe2Ban[wan] = wan;
        bc = Spe_Atom_Cut1[wan];
        dx = PI/sqrt(Scale_Grid_Ecut);
        Nd = 2*(int)(bc/dx) + 1;
        dx = 2.0*bc/(double)(Nd-1);
        dv_EH0[wan] = dx;

        for (n1=0; n1<Nd; n1++){
          g0[n1] = dx*(double)n1 - bc;
        }

        gnum = 0;
        y = 0.0;

        Sx = Spe_Atom_Cut1[wan] + 0.0;
        Dx = Spe_Atom_Cut1[wan] - 0.0;

        for (n3=0; n3<Nd; n3++){

          z = g0[n3];
          tmp0 = z*z;
	  for (n1=0; n1<CoarseGL_Mesh; n1++){

            x = 0.50*(Dx*CoarseGL_Abscissae[n1] + Sx);
            xx = 0.5*log(x*x + tmp0);

            GridX_EH0[wan][gnum] = x;
            GridY_EH0[wan][gnum] = y;
            GridZ_EH0[wan][gnum] = z;

            rho0 = KumoF( Spe_Num_Mesh_PAO[wan], xx,
                          Spe_PAO_XV[wan], Spe_PAO_RV[wan], Spe_Atomic_Den[wan]);

            Arho_EH0[wan][gnum] = rho0;
            Wt_EH0[wan][gnum] = PI*x*CoarseGL_Weight[n1]*Dx;

            gnum++;
          }

        } /* n3 */

        TGN_EH0[wan] = gnum;

        if (2<=level_stdout){
          printf("<Calc_EH0> B spe=%2d 1D-grids=%2d 3D-grids=%2d\n",wan,Nd,gnum);fflush(stdout);
        }

      } /* wan */

      /* free */
      free(g0);

    } /* #pragma omp parallel */

    dtime(&etime);
    if(myid==0 && measure_time){
      printf("Time for part1 of EH0=%18.5f\n",etime-stime);fflush(stdout);
    }

  } /* if (MD_iter==1) */

  /****************************************************
    calculation of scaling factors:
  ****************************************************/

  if (MD_iter==1){

    for (wan1=0; wan1<SpeciesNum; wan1++){

      r1 = Spe_Atom_Cut1[wan1];
      Z1 = Spe_Core_Charge[wan1];

      for (wan2=0; wan2<SpeciesNum; wan2++){

        /* EH0_TwoCenter_at_Cutoff is parallelized by OpenMP */
        EH0_TwoCenter_at_Cutoff(wan1, wan2, EH0ij);

        r2 = Spe_Atom_Cut1[wan2];
        Z2 = Spe_Core_Charge[wan2];
        tmp0 = Z1*Z2/(r1+r2);


        if (1.0e-20<fabs(EH0ij[0])){
          EH0_scaling[wan1][wan2] = tmp0/EH0ij[0];
        }
        else{
          EH0_scaling[wan1][wan2] = 0.0;
        }

      }
    }
  }
  /*(yshiihara) above part can be neglected because it must be performed in force part */

  /****************************************************
                -1/2\int n^a(r) V^a_H dr
  ****************************************************/

  dtime(&stime);


  /* allocation of array */
  /* begin(yshiihara) */
  /* end(yshiihara) */

    /* begin(yshiihara) */
#pragma omp parallel shared(Gxyz,atv,time_per_atom,RMI1,EH0_scaling,natn,ncn,FNAN,WhatSpecies,M2G,Matomnum,My_Stress_threads) private(Mc_AN,Stime_atom,Gc_AN,wan1,h_AN,Gh_AN,wan2,factor,Etime_atom,TmpEH0,lx,ly,lz,Rn)
  {
    /* end(yshiihara) */

    double EH0ij[4];


    ForceRange range = Force_Range(Matomnum);

    while (Next_Force_Atom(&range, &Mc_AN, &Gc_AN, &wan1, &Stime_atom)){

      for (h_AN=0; Force_Neighbor(Gc_AN, h_AN, &Gh_AN, &wan2); h_AN++){

	/* begin(yshiihara) */
	Rn = ncn[Gc_AN][h_AN];
	lx = Gxyz[Gc_AN][1] - Gxyz[Gh_AN][1] - atv[Rn][1];
	ly = Gxyz[Gc_AN][2] - Gxyz[Gh_AN][2] - atv[Rn][2];
	lz = Gxyz[Gc_AN][3] - Gxyz[Gh_AN][3] - atv[Rn][3];
	/* end(yshiihara) */

	if (h_AN==0) factor = 1.0;
	else         factor = EH0_scaling[wan1][wan2];

	EH0_TwoCenter(Gc_AN, h_AN, EH0ij);


	/* begin(yshiihara) */

	Add_Stress_Product(My_Stress_threads[range.id], -0.25*factor, lx, ly, lz,
                           EH0ij[1], EH0ij[2], EH0ij[3]);


	/* end(yshiihara) */

	if (h_AN==0) factor = 1.0;
	else         factor = EH0_scaling[wan2][wan1];

	EH0_TwoCenter(Gh_AN, RMI1[Mc_AN][h_AN][0], EH0ij);

	/* begin(yshiihara) */

	Add_Stress_Product(My_Stress_threads[range.id], 0.25*factor, lx, ly, lz,
                           EH0ij[1], EH0ij[2], EH0ij[3]);


	/* end(yshiihara) */

      } /* h_AN */

      dtime(&Etime_atom);
      time_per_atom[Gc_AN] += Etime_atom - Stime_atom;

    } /* Mc_AN */
  } /* #pragma omp parallel */

  /* begin(yshiihara) */

  reduce_thread_stress(myid, " Components of stress (H0) : ", My_Stress_threads, Nthrds0, 1.0, 1);
  /* end(yshiihara) */

  /* begin(yshiihara) */

  /* freeing of array */
  /* begin(yshiihara) */


  /* measuring elapsed time */

  dtime(&etime);
  if(myid==0 && measure_time){
    printf("Time for part2 of EH0=%18.5f\n",etime-stime);fflush(stdout);
  }

}

void Stress_H1()
{
  int k1,k2,k3;
  int N2D,GNs,GN,BN_CB;
  int N3[4];
  double time0;
  double tmp0;
  double Gx,Gy,Gz,fac_invG2;
  double TStime,TEtime,etime;
  int numprocs,myid,tag=999,ID,IDS,IDR;
  MPI_Status stat;
  MPI_Request request;

  /* Stress */
  double My_Stress[9] = {0};
  double      sumt[9];
  double      invG4,tmp1;
  int       i,j;

  double   *ReRhok,*ImRhok;

  /* allocation of arrays */

  ReRhok = (double*)malloc(sizeof(double)*My_Max_NumGridB);
  for (i=0; i<My_Max_NumGridB; i++) ReRhok[i] = 0.0;
  ImRhok = (double*)malloc(sizeof(double)*My_Max_NumGridB);
  for (i=0; i<My_Max_NumGridB; i++) ImRhok[i] = 0.0;

  /* initialization of arrays */


  /* MPI */
  MPI_Comm_size(mpi_comm_level1,&numprocs);
  MPI_Comm_rank(mpi_comm_level1,&myid);

  /*if (myid==Host_ID && 0<level_stdout){
    printf("<Stress>  Poisson's equation using FFT...\n");
    }*/

  MPI_Barrier(mpi_comm_level1);
  dtime(&TStime);

  /****************************************************
            FFT of difference charge density
  ****************************************************/

  etime = FFT_Density(0,ReRhok,ImRhok);

  /****************************************************
                       4*PI/G2/N^3
  ****************************************************/

  tmp0 = 1.0/((double)Ngrid1*Ngrid2*Ngrid3);

  const size_t cb_start = FFT_CB_Start(myid, numprocs);

  for (BN_CB=0; BN_CB<My_NumGridB_CB; BN_CB++){

    if (cb_start+BN_CB==0) continue;
    OpenMX_FFT_CB_Vector(cb_start + BN_CB, Ngrid1, Ngrid2, Ngrid3, rtv,
                         &k1, &k2, &k3, &Gx, &Gy, &Gz);
    invG4 =  tmp0/(Gx*Gx + Gy*Gy + Gz*Gz);
    invG4 = 4.0*PI*invG4*invG4*(double)F_dVHart_flag;
    tmp1  = ReRhok[BN_CB]*ReRhok[BN_CB]+ImRhok[BN_CB]*ImRhok[BN_CB];
    tmp1  = tmp1*Cell_Volume;

    {
      My_Stress[0] += invG4*Gx*Gx*tmp1;
      My_Stress[1] += invG4*Gy*Gx*tmp1;
      My_Stress[2] += invG4*Gz*Gx*tmp1;
      My_Stress[3] += invG4*Gx*Gy*tmp1;
      My_Stress[4] += invG4*Gy*Gy*tmp1;
      My_Stress[5] += invG4*Gz*Gy*tmp1;
      My_Stress[6] += invG4*Gx*Gz*tmp1;
      My_Stress[7] += invG4*Gy*Gz*tmp1;
      My_Stress[8] += invG4*Gz*Gz*tmp1;
    }
  }

  reduce_stress(myid, " Components of stress (H1_G) : ", My_Stress, 1);

  /* freeing of arrays */

  free(ReRhok);
  free(ImRhok);

  /* for time */
  MPI_Barrier(mpi_comm_level1);
  dtime(&TEtime);
  time0 = TEtime - TStime;
  return;
}




void Stress_plus_U_dual(double *****CDM0, StressPart *My_Stress_threads, int Nthrds0)
{
  int i,j;
  int numprocs,myid;

  MPI_Status stat;
  MPI_Request request;

  MPI_Comm_size(mpi_comm_level1,&numprocs);
  MPI_Comm_rank(mpi_comm_level1,&myid);

  if (myid==Host_ID && 0<level_stdout){
    printf("  Stress calculation: DFT+U\n");fflush(stdout);
  }


  /* allocation of array */


  /* OpenMP threading for Mc_AN loop */

#pragma omp parallel shared(List_YOUSO,Matomnum,M2G,WhatSpecies,natn,ncn,F_G2M,Spe_Total_NO,Gxyz,atv,FNAN,RMI1,v_eff,OLP,SpinP_switch,CDM0,My_Stress_threads)
  {
    int i,j,k,Mc_AN,so,Rn,Gc_AN,Cwan;
    int spin,Gh_AN,Mh_AN,Hwan,h_AN,spinmax;
      double tmp,tmp1,tmp2,tmp3;
    double dEx,dEy,dEz,dege;
    double lx,ly,lz;


    ForceRange range = Force_Range(Matomnum);

    if (SpinP_switch==0){
      spinmax = 0;
      dege = 2.0;
    }
    else{
      spinmax = 1;
      dege = 1.0;
    }

    /* loop for Mc_AN */

    while (Next_Force_Atom(&range, &Mc_AN, &Gc_AN, &Cwan, NULL)){

      for (h_AN=0; Force_Neighbor(Gc_AN, h_AN, &Gh_AN, &Hwan); h_AN++){
        Mh_AN = F_G2M[Gh_AN];

	Rn = ncn[Gc_AN][h_AN];
	lx = Gxyz[Gc_AN][1] - Gxyz[Gh_AN][1] - atv[Rn][1];
	ly = Gxyz[Gc_AN][2] - Gxyz[Gh_AN][2] - atv[Rn][2];
	lz = Gxyz[Gc_AN][3] - Gxyz[Gh_AN][3] - atv[Rn][3];

        dEx = 0.0;
        dEy = 0.0;
        dEz = 0.0;

        for (spin=0; spin<=spinmax; spin++){
	  for (i=0; i<Spe_Total_NO[Cwan]; i++){
	    for (j=0; j<Spe_Total_NO[Hwan]; j++){

              tmp1 = 0.0;
              tmp2 = 0.0;
              tmp3 = 0.0;

	      for (k=0; k<Spe_Total_NO[Cwan]; k++){
		tmp = v_eff[spin][Mc_AN][i][k];
		tmp1 += tmp*OLP[1][Mc_AN][h_AN][k][j];
		tmp2 += tmp*OLP[2][Mc_AN][h_AN][k][j];
		tmp3 += tmp*OLP[3][Mc_AN][h_AN][k][j];
	      }

	      for (k=0; k<Spe_Total_NO[Hwan]; k++){
		tmp = v_eff[spin][Mh_AN][k][j];
		tmp1 += tmp*OLP[1][Mc_AN][h_AN][i][k];
		tmp2 += tmp*OLP[2][Mc_AN][h_AN][i][k];
		tmp3 += tmp*OLP[3][Mc_AN][h_AN][i][k];
	      }

	      dEx += dege*tmp1*CDM0[spin][Mc_AN][h_AN][i][j];
	      dEy += dege*tmp2*CDM0[spin][Mc_AN][h_AN][i][j];
	      dEz += dege*tmp3*CDM0[spin][Mc_AN][h_AN][i][j];
	    }
	  }
	} /* spin */

	Add_Stress_Product(My_Stress_threads[range.id], 0.5, lx, ly, lz, dEx, dEy, dEz);

      } /* h_AN */
    } /* Mc_AN */

  } /* #pragma omp parallel */

  /* sum up stress */

  reduce_thread_stress(myid, " Components of stress (DFT+U, dual) : ", My_Stress_threads, Nthrds0, 1.0, F_U_flag);

  /* freeing of array */


}
