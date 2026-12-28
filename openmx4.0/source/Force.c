/**********************************************************************
  Force.c:
  
     Force.c is a subroutine to calculate force on atoms.

  Log of Force.c:

     22/Nov/2001  Released by T. Ozaki
     18/Apr/2013  Force3() modified by A.M. Ito

***********************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <string.h>
#include "openmx_common.h"
#include "force_density.h"
#include "force_projector.h"
#include "mpi.h"
#include <omp.h>

#include "openmx_profile.h"

#define measure_time 0

/* These waits are inside the Force interval, unlike its entry barrier. */
static void force_barrier(void)
{
  double start = OpenMX_StartTimer(0);
  MPI_Barrier(mpi_comm_level1);
  OpenMX_StopTimer(PROFILE_FORCE_BARRIER, start, 0);
}


static void dHCH_SO(double *sumx0r, double *sumx0i, double *sumy0r, double *sumy0i, double *sumz0r, double *sumz0i,
		    double *sumx1r, double *sumx1i, double *sumy1r, double *sumy1i, double *sumz1r, double *sumz1i,
		    double *sumx2r, double *sumx2i, double *sumy2r, double *sumy2i, double *sumz2r, double *sumz2i,
		    double fugou,
		    int Mc_AN, int k,  int m,
		    int Mj_AN, int kl, int n,
		    int kg, int wakg,
		    double penalty_value, 
		    double *****OLP1);

static void Force4();

OPENMX_STANDALONE_DERIVATIVE(Force)

double Force_With_VNA(double *****H0, double ******DS_NL, double *****OLP,
                      double *****CDM, double *****EDM, double *vna)
{
  static int firsttime=1;
  int Nc,GNc,GRc,Cwan,s1,s2;
  int Mc_AN,Gc_AN,MNc,start_q_AN;
  double x,y,z,dx,dy,dz,tmp0,tmp1,tmp2,tmp3;
  double xx,r2;
  double sumx,sumy,sumz,r,dege,pref;
  int i,j,k,Hwan,Qwan,so,p0,q,q0;
  int h_AN,Gh_AN,q_AN,Gq_AN;
  int ian,jan,kl,spin,spinmax,al,be,p;
  int Mh_AN,Mq_AN,n;
  double time0;
  double dum;
  double dEx,dEy,dEz;
  double Cxyz[4];
  double *Fx,*Fy,*Fz;
  double ***HUx;
  double ***HUy;
  double ***HUz;
  double Re00x,Re00y,Re00z;
  double Re11x,Re11y,Re11z;
  double Re01x,Re01y,Re01z;
  double Im00x,Im00y,Im00z;
  double Im11x,Im11y,Im11z;
  double Im01x,Im01y,Im01z;
  double TStime,TEtime;
  int myid;
  double Stime_atom, Etime_atom;
  /* for OpenMP */
  double stime;


  /* MPI */
  MPI_Comm_rank(mpi_comm_level1,&myid);

  MPI_Barrier(mpi_comm_level1);
  dtime(&TStime);
  OpenMX_ProfileMemory(PROFILE_FORCE_START);
  stime = OpenMX_StartTimer(0);

  /****************************************************
   allocation of arrays:
  ****************************************************/

  Force_Components(&Fx, &Fy, &Fz);

  const int needs_local_gradient =
      (Hub_U_switch || Constraint_NCS_switch>=1 || Zeeman_NCS_switch || Zeeman_NCO_switch)
      && F_U_flag && Hub_U_occupation==2 && Cnt_switch;
  ForceDensity density = Prepare_Force_Density(CDM, Constraint_NCS_switch>=1, firsttime);
  double *****CDM0 = density.real;
  double *****iDM0 = density.imag;
  firsttime = 0;

  /****************************************************
                      #1 of force

              -\int \delta V_H drho_a/dx dr
                         and 
                force induced from PCC
              +\int V_XC drho_pcc/dx dr
  ****************************************************/

  if (MYID_MPI_COMM_WORLD==Host_ID && 0<level_stdout){
    printf("  Force calculation #1\n");fflush(stdout);
  }

  OpenMX_StopTimer(PROFILE_FORCE_SETUP, stime, 0);
  stime = OpenMX_StartTimer(0);

  Prepare_Reference_Grid(1);

#pragma omp parallel shared(myid,Spe_OpenCore_flag,Spe_Atomic_PCC,Spe_VPS_RV,Spe_VPS_XV,Spe_Num_Mesh_VPS,Spe_PAO_RV,Spe_Atomic_Den,Spe_PAO_XV,Spe_Num_Mesh_PAO,time_per_atom,level_stdout,GridVol,Vxc_Grid,RefVxc_Grid,SpinP_switch,F_Vxc_flag,PCC_switch,dVHart_Grid,F_dVHart_flag,Gxyz,atv,MGridListAtom,CellListAtom,GridListAtom,GridN_Atom,WhatSpecies,M2G,Matomnum) private(Mc_AN,Stime_atom,Etime_atom,Gc_AN,Cwan,sumx,sumy,sumz,Nc,GNc,GRc,MNc,Cxyz,x,y,z,dx,dy,dz,r,r2,tmp0,tmp1,tmp2,xx)
  {


    ForceRange range = Force_Range(Matomnum);

    while (Next_Force_Atom(&range, &Mc_AN, &Gc_AN, &Cwan, &Stime_atom)){

      sumx = 0.0;
      sumy = 0.0;
      sumz = 0.0;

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
	  sumx += tmp1*dx;
	  sumy += tmp1*dy;
	  sumz += tmp1*dz;

          /* contribution of Exc^(0) */

          if (Exc0_correction_flag==1){
  	    tmp1 = RefVxc_Grid[MNc]*tmp0/r*F_Vxc_flag;
	    sumx += tmp1*dx;
	    sumy += tmp1*dy;
	    sumz += tmp1*dz;
	  }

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

            /* contribution of Exc^(0) */

            if (Exc0_correction_flag==1){
	      tmp2 = 2.0*RefVxc_Grid[MNc];
	      tmp1 = tmp2*tmp0/r;
	      sumx += tmp1*dx;
	      sumy += tmp1*dy;
	      sumz += tmp1*dz;
	    }
	  }
	}
      }

      Gxyz[Gc_AN][17] = -sumx*GridVol;
      Gxyz[Gc_AN][18] = -sumy*GridVol;
      Gxyz[Gc_AN][19] = -sumz*GridVol;

      Report_Force_Term("1", myid, Mc_AN, Gxyz[Gc_AN][17], Gxyz[Gc_AN][18], Gxyz[Gc_AN][19]);

      dtime(&Etime_atom);
      time_per_atom[Gc_AN] += Etime_atom - Stime_atom;
    }

  } /* #pragma omp parallel */

  OpenMX_StopTimer(PROFILE_FORCE_ATOMIC, stime, 0);

  /****************************************************
     added by T.Ohwaki

                      #1' of force
     contribution from an artificial wall applied 
     in the ESM method so that atoms cannot go beyond 
     the boundary of the unit cell along the a-axis.
  ****************************************************/

  if (ESM_switch!=0){

    double fx,xb,x0,x,a;

    /* modified by AdvanceSoft */
    xb = Grid_Origin[ESM_direction] + tv[1][ESM_direction];
    a = ESM_wall_height/pow(1.89,3.0);

    for (Mc_AN=1; Mc_AN<=Matomnum; Mc_AN++){

      Gc_AN = M2G[Mc_AN];
      x = Gxyz[Gc_AN][ESM_direction];
      x0 = xb - ESM_wall_position;
      dx = x - x0;

      if (0.0<dx){
        fx = 3.0*a*dx*dx;
      }
      else {
        fx = 0.0;
      }

      Gxyz[Gc_AN][16+ESM_direction] += fx;

      /*                                                                                                                          
      printf("Gc_AN=%2d fx=%15.12f\n",Gc_AN,fx);fflush(stdout);                                                                   
      */

      /* add an artifical force if required. */

      if(Arti_Force==1){
        if(Gc_AN==1) Gxyz[1][16+ESM_direction] += Arti_Grad;
        if(myid==0) printf("    adding force at the proc. 'Force #1' \n");
      }
    }
  }

  /****************************************************
   contraction

   H0
   OLP
  ****************************************************/

  force_barrier();
  
  Prepare_Force_Overlap(H0, OLP);

  force_barrier();

  /****************************************************
                      #2 of force

   kinetic operator and contribution from the Hubbard 
   term with the full representation in calculating 
   the occupation number
  ****************************************************/

  stime = OpenMX_StartTimer(0);

  if (MYID_MPI_COMM_WORLD==Host_ID && 0<level_stdout){
    printf("  Force calculation #2\n");fflush(stdout);
  }

  Kinetic_Derivatives(H0, OLP, density, NULL, myid);
  OpenMX_StopTimer(PROFILE_FORCE_KINETIC, stime, 0);

  /****************************************************
                      #3 of Force

               dn/dx * (VNA + dVH + Vxc)
            or
               dn/dx * (dVH + Vxc)
  ****************************************************/

  stime = OpenMX_StartTimer(0);

  if (MYID_MPI_COMM_WORLD==Host_ID && 0<level_stdout){
    printf("  Force calculation #3\n");fflush(stdout);
  }

  Integrate_Grid_Gradient(myid, NULL, 0);

  OpenMX_StopTimer(PROFILE_FORCE_GRID, stime, 0);

  /****************************************************
                      #4 of Force

       Force4:   n * dVNA/dx
       Force4B:  from separable VNA projectors
  ****************************************************/

  stime = OpenMX_StartTimer(0);

  if (MYID_MPI_COMM_WORLD==Host_ID && 0<level_stdout){
    printf("  Force calculation #4\n");fflush(stdout);
  }

  if (ProExpn_VNA==0 && F_VNA_flag==1){
    Force4();
  }
  else if (ProExpn_VNA==1 && F_VNA_flag==1){
    Neutral_Force(density, vna);
  }

  OpenMX_StopTimer(PROFILE_FORCE_VNA, stime, 0);

  /****************************************************
                      #5 of Force

               Contribution from overlap
  ****************************************************/

  stime = OpenMX_StartTimer(0);

  if (MYID_MPI_COMM_WORLD==Host_ID && 0<level_stdout){
    printf("  Force calculation #5\n");fflush(stdout);
  }

  Overlap_Derivatives(OLP, EDM, Fx, Fy, Fz, NULL);

  OpenMX_StopTimer(PROFILE_FORCE_OVERLAP, stime, 0);

  /****************************************************
                  add #5 of Force
  ****************************************************/

  for (Mc_AN=1; Mc_AN<=Matomnum; Mc_AN++){

    Gc_AN = M2G[Mc_AN];

    Gxyz[Gc_AN][17] += Fx[Mc_AN];
    Gxyz[Gc_AN][18] += Fy[Mc_AN];
    Gxyz[Gc_AN][19] += Fz[Mc_AN];

    Report_Force_Term("5", myid, Mc_AN, Fx[Mc_AN], Fy[Mc_AN], Fz[Mc_AN]);
  }

  /****************************************************************
   In case that the dual representation is used for evaluation of
   the occupation number in the LDA+U method, the following force
   term is added.
  ****************************************************************/

  if (needs_local_gradient && SpinP_switch!=3){

    Allocate_Real_Gradient(&HUx, &HUy, &HUz);
  }

  if ( (Hub_U_switch==1 || 1<=Constraint_NCS_switch || Zeeman_NCS_switch==1 || Zeeman_NCO_switch==1)
        && F_U_flag==1 && Hub_U_occupation==2){

    if (MYID_MPI_COMM_WORLD==Host_ID)  printf("  Force calculation for LDA_U with dual\n");fflush(stdout);

    for (Mc_AN=1; Mc_AN<=Matomnum; Mc_AN++){
      Fx[Mc_AN] = 0.0;
      Fy[Mc_AN] = 0.0;
      Fz[Mc_AN] = 0.0;
    }

    /****************************************************
      if (SpinP_switch!=3)

      collinear case
    ****************************************************/

    if (SpinP_switch!=3){

      if (SpinP_switch==0){
	spinmax = 0;
	dege = 2.0;
      }
      else{
	spinmax = 1;
	dege = 1.0;
      }

      for (Mc_AN=1; Mc_AN<=Matomnum; Mc_AN++){

	dtime(&Stime_atom);

	Gc_AN = M2G[Mc_AN];
	Cwan = WhatSpecies[Gc_AN];

	for (spin=0; spin<=spinmax; spin++){

	  for (h_AN=1; h_AN<=FNAN[Gc_AN]; h_AN++){

	    Gh_AN = natn[Gc_AN][h_AN];
	    Mh_AN = F_G2M[Gh_AN];
	    Hwan = WhatSpecies[Gh_AN];

	    /* non-orbital optimization */

	    if (Cnt_switch==0){

	      for (i=0; i<Spe_Total_NO[Cwan]; i++){
		for (j=0; j<Spe_Total_NO[Hwan]; j++){

                  tmp1 = 0.0;
                  tmp2 = 0.0;
                  tmp3 = 0.0;

		  for (k=0; k<Spe_Total_NO[Cwan]; k++){
		    tmp1 += v_eff[spin][Mc_AN][i][k]*OLP[1][Mc_AN][h_AN][k][j];
		    tmp2 += v_eff[spin][Mc_AN][i][k]*OLP[2][Mc_AN][h_AN][k][j];
		    tmp3 += v_eff[spin][Mc_AN][i][k]*OLP[3][Mc_AN][h_AN][k][j];
		  }

		  for (k=0; k<Spe_Total_NO[Hwan]; k++){
		    tmp1 += v_eff[spin][Mh_AN][k][j]*OLP[1][Mc_AN][h_AN][i][k];
		    tmp2 += v_eff[spin][Mh_AN][k][j]*OLP[2][Mc_AN][h_AN][i][k];
		    tmp3 += v_eff[spin][Mh_AN][k][j]*OLP[3][Mc_AN][h_AN][i][k];
		  }

		  dx = tmp1*dege*CDM[spin][Mc_AN][h_AN][i][j];
		  dy = tmp2*dege*CDM[spin][Mc_AN][h_AN][i][j];
		  dz = tmp3*dege*CDM[spin][Mc_AN][h_AN][i][j];

		  Fx[Mc_AN] += dx;
		  Fy[Mc_AN] += dy;
		  Fz[Mc_AN] += dz;
		}
	      }
	    }

	    /* orbital optimization */

	    else if (Cnt_switch==1){

	      /* HUx, HUy, HUz for primitive orbital */

	      for (i=0; i<Spe_Total_NO[Cwan]; i++){
		for (j=0; j<Spe_Total_NO[Hwan]; j++){

                  tmp1 = 0.0;
                  tmp2 = 0.0;
                  tmp3 = 0.0;

		  for (k=0; k<Spe_Total_NO[Cwan]; k++){
		    tmp1 += v_eff[spin][Mc_AN][i][k]*OLP[1][Mc_AN][h_AN][k][j];
		    tmp2 += v_eff[spin][Mc_AN][i][k]*OLP[2][Mc_AN][h_AN][k][j];
		    tmp3 += v_eff[spin][Mc_AN][i][k]*OLP[3][Mc_AN][h_AN][k][j];
		  }

		  for (k=0; k<Spe_Total_NO[Hwan]; k++){
		    tmp1 += v_eff[spin][Mh_AN][k][j]*OLP[1][Mc_AN][h_AN][i][k];
		    tmp2 += v_eff[spin][Mh_AN][k][j]*OLP[2][Mc_AN][h_AN][i][k];
		    tmp3 += v_eff[spin][Mh_AN][k][j]*OLP[3][Mc_AN][h_AN][i][k];
		  }

		  HUx[0][i][j] = tmp1;
		  HUy[0][i][j] = tmp2;
		  HUz[0][i][j] = tmp3;
		}
	      }

	      /* contract HUx, HUy, HUz */

	      for (al=0; al<Spe_Total_CNO[Cwan]; al++){
		for (be=0; be<Spe_Total_CNO[Hwan]; be++){

                  tmp1 = 0.0;
                  tmp2 = 0.0;
                  tmp3 = 0.0;

		  for (p=0; p<Spe_Specified_Num[Cwan][al]; p++){
		    p0 = Spe_Trans_Orbital[Cwan][al][p];
		    for (q=0; q<Spe_Specified_Num[Hwan][be]; q++){
		      q0 = Spe_Trans_Orbital[Hwan][be][q];
                      tmp0 = CntCoes[Mc_AN][al][p]*CntCoes[Mh_AN][be][q];
		      tmp1 += tmp0*HUx[0][p0][q0];
		      tmp2 += tmp0*HUy[0][p0][q0];
		      tmp3 += tmp0*HUz[0][p0][q0];
		    }
		  }

		  dx = tmp1*dege*CDM[spin][Mc_AN][h_AN][al][be];
		  dy = tmp2*dege*CDM[spin][Mc_AN][h_AN][al][be];
		  dz = tmp3*dege*CDM[spin][Mc_AN][h_AN][al][be];

		  Fx[Mc_AN] += dx;
		  Fy[Mc_AN] += dy;
		  Fz[Mc_AN] += dz;
		}
	      }

	    }

	  }
	}

	dtime(&Etime_atom);
	time_per_atom[Gc_AN] += Etime_atom - Stime_atom;
      }

    }

    /****************************************************
      if (SpinP_switch==3)

      spin non-collinear
    ****************************************************/

    else {

      for (Mc_AN=1; Mc_AN<=Matomnum; Mc_AN++){

	dtime(&Stime_atom);

	Gc_AN = M2G[Mc_AN];
	Cwan = WhatSpecies[Gc_AN];

	for (h_AN=1; h_AN<=FNAN[Gc_AN]; h_AN++){

	  Gh_AN = natn[Gc_AN][h_AN];
	  Mh_AN = F_G2M[Gh_AN];
	  Hwan = WhatSpecies[Gh_AN];

          kl = RMI1[Mc_AN][h_AN][0];

	  for (i=0; i<Spe_Total_NO[Cwan]; i++){
	    for (j=0; j<Spe_Total_NO[Hwan]; j++){

              Re00x = 0.0;  Re00y = 0.0;   Re00z = 0.0;
              Re11x = 0.0;  Re11y = 0.0;   Re11z = 0.0;
              Re01x = 0.0;  Re01y = 0.0;   Re01z = 0.0;

              Im00x = 0.0;  Im00y = 0.0;   Im00z = 0.0;
              Im11x = 0.0;  Im11y = 0.0;   Im11z = 0.0;
              Im01x = 0.0;  Im01y = 0.0;   Im01z = 0.0;

	      for (k=0; k<Spe_Total_NO[Cwan]; k++){

		Re00x += NC_v_eff[0][0][Mc_AN][i][k].r * OLP[1][Mc_AN][h_AN][k][j];
		Re00y += NC_v_eff[0][0][Mc_AN][i][k].r * OLP[2][Mc_AN][h_AN][k][j];
		Re00z += NC_v_eff[0][0][Mc_AN][i][k].r * OLP[3][Mc_AN][h_AN][k][j];

		Re11x += NC_v_eff[1][1][Mc_AN][i][k].r * OLP[1][Mc_AN][h_AN][k][j];
		Re11y += NC_v_eff[1][1][Mc_AN][i][k].r * OLP[2][Mc_AN][h_AN][k][j];
		Re11z += NC_v_eff[1][1][Mc_AN][i][k].r * OLP[3][Mc_AN][h_AN][k][j];

		Re01x += NC_v_eff[0][1][Mc_AN][i][k].r * OLP[1][Mc_AN][h_AN][k][j];
		Re01y += NC_v_eff[0][1][Mc_AN][i][k].r * OLP[2][Mc_AN][h_AN][k][j];
		Re01z += NC_v_eff[0][1][Mc_AN][i][k].r * OLP[3][Mc_AN][h_AN][k][j];

		Im00x += NC_v_eff[0][0][Mc_AN][i][k].i * OLP[1][Mc_AN][h_AN][k][j];
		Im00y += NC_v_eff[0][0][Mc_AN][i][k].i * OLP[2][Mc_AN][h_AN][k][j];
		Im00z += NC_v_eff[0][0][Mc_AN][i][k].i * OLP[3][Mc_AN][h_AN][k][j];

		Im11x += NC_v_eff[1][1][Mc_AN][i][k].i * OLP[1][Mc_AN][h_AN][k][j];
		Im11y += NC_v_eff[1][1][Mc_AN][i][k].i * OLP[2][Mc_AN][h_AN][k][j];
		Im11z += NC_v_eff[1][1][Mc_AN][i][k].i * OLP[3][Mc_AN][h_AN][k][j];

		Im01x += NC_v_eff[0][1][Mc_AN][i][k].i * OLP[1][Mc_AN][h_AN][k][j];
		Im01y += NC_v_eff[0][1][Mc_AN][i][k].i * OLP[2][Mc_AN][h_AN][k][j];
		Im01z += NC_v_eff[0][1][Mc_AN][i][k].i * OLP[3][Mc_AN][h_AN][k][j];

	      }

	      for (k=0; k<Spe_Total_NO[Hwan]; k++){

		Re00x += NC_v_eff[0][0][Mh_AN][k][j].r * OLP[1][Mc_AN][h_AN][i][k];
		Re00y += NC_v_eff[0][0][Mh_AN][k][j].r * OLP[2][Mc_AN][h_AN][i][k];
		Re00z += NC_v_eff[0][0][Mh_AN][k][j].r * OLP[3][Mc_AN][h_AN][i][k];

		Re11x += NC_v_eff[1][1][Mh_AN][k][j].r * OLP[1][Mc_AN][h_AN][i][k];
		Re11y += NC_v_eff[1][1][Mh_AN][k][j].r * OLP[2][Mc_AN][h_AN][i][k];
		Re11z += NC_v_eff[1][1][Mh_AN][k][j].r * OLP[3][Mc_AN][h_AN][i][k];

		Re01x += NC_v_eff[0][1][Mh_AN][k][j].r * OLP[1][Mc_AN][h_AN][i][k];
		Re01y += NC_v_eff[0][1][Mh_AN][k][j].r * OLP[2][Mc_AN][h_AN][i][k];
		Re01z += NC_v_eff[0][1][Mh_AN][k][j].r * OLP[3][Mc_AN][h_AN][i][k];

		Im00x += NC_v_eff[0][0][Mh_AN][k][j].i * OLP[1][Mc_AN][h_AN][i][k];
		Im00y += NC_v_eff[0][0][Mh_AN][k][j].i * OLP[2][Mc_AN][h_AN][i][k];
		Im00z += NC_v_eff[0][0][Mh_AN][k][j].i * OLP[3][Mc_AN][h_AN][i][k];

		Im11x += NC_v_eff[1][1][Mh_AN][k][j].i * OLP[1][Mc_AN][h_AN][i][k];
		Im11y += NC_v_eff[1][1][Mh_AN][k][j].i * OLP[2][Mc_AN][h_AN][i][k];
		Im11z += NC_v_eff[1][1][Mh_AN][k][j].i * OLP[3][Mc_AN][h_AN][i][k];

		Im01x += NC_v_eff[0][1][Mh_AN][k][j].i * OLP[1][Mc_AN][h_AN][i][k];
		Im01y += NC_v_eff[0][1][Mh_AN][k][j].i * OLP[2][Mc_AN][h_AN][i][k];
		Im01z += NC_v_eff[0][1][Mh_AN][k][j].i * OLP[3][Mc_AN][h_AN][i][k];

	      }

	      dx =      Re00x*CDM0[0][Mc_AN][h_AN][i][j]
                  +     Re11x*CDM0[1][Mc_AN][h_AN][i][j]
                  + 2.0*Re01x*CDM0[2][Mc_AN][h_AN][i][j]
                  -     Im00x*iDM0[0][Mc_AN][h_AN][i][j]
                  -     Im11x*iDM0[1][Mc_AN][h_AN][i][j]
                  - 2.0*Im01x*CDM0[3][Mc_AN][h_AN][i][j];

	      dy =      Re00y*CDM0[0][Mc_AN][h_AN][i][j]
                  +     Re11y*CDM0[1][Mc_AN][h_AN][i][j]
                  + 2.0*Re01y*CDM0[2][Mc_AN][h_AN][i][j]
                  -     Im00y*iDM0[0][Mc_AN][h_AN][i][j]
                  -     Im11y*iDM0[1][Mc_AN][h_AN][i][j]
                  - 2.0*Im01y*CDM0[3][Mc_AN][h_AN][i][j];

	      dz =      Re00z*CDM0[0][Mc_AN][h_AN][i][j]
                  +     Re11z*CDM0[1][Mc_AN][h_AN][i][j]
                  + 2.0*Re01z*CDM0[2][Mc_AN][h_AN][i][j]
                  -     Im00z*iDM0[0][Mc_AN][h_AN][i][j]
                  -     Im11z*iDM0[1][Mc_AN][h_AN][i][j]
                  - 2.0*Im01z*CDM0[3][Mc_AN][h_AN][i][j];

	      Fx[Mc_AN] += 0.5*dx;
	      Fy[Mc_AN] += 0.5*dy;
	      Fz[Mc_AN] += 0.5*dz;

              Re00x = 0.0;  Re00y = 0.0;   Re00z = 0.0;
              Re11x = 0.0;  Re11y = 0.0;   Re11z = 0.0;
              Re01x = 0.0;  Re01y = 0.0;   Re01z = 0.0;

              Im00x = 0.0;  Im00y = 0.0;   Im00z = 0.0;
              Im11x = 0.0;  Im11y = 0.0;   Im11z = 0.0;
              Im01x = 0.0;  Im01y = 0.0;   Im01z = 0.0;

	      for (k=0; k<Spe_Total_NO[Hwan]; k++){

		Re00x += NC_v_eff[0][0][Mh_AN][j][k].r * OLP[1][Mc_AN][h_AN][i][k];
		Re00y += NC_v_eff[0][0][Mh_AN][j][k].r * OLP[2][Mc_AN][h_AN][i][k];
		Re00z += NC_v_eff[0][0][Mh_AN][j][k].r * OLP[3][Mc_AN][h_AN][i][k];

		Re11x += NC_v_eff[1][1][Mh_AN][j][k].r * OLP[1][Mc_AN][h_AN][i][k];
		Re11y += NC_v_eff[1][1][Mh_AN][j][k].r * OLP[2][Mc_AN][h_AN][i][k];
		Re11z += NC_v_eff[1][1][Mh_AN][j][k].r * OLP[3][Mc_AN][h_AN][i][k];

		Re01x += NC_v_eff[0][1][Mh_AN][j][k].r * OLP[1][Mc_AN][h_AN][i][k];
		Re01y += NC_v_eff[0][1][Mh_AN][j][k].r * OLP[2][Mc_AN][h_AN][i][k];
		Re01z += NC_v_eff[0][1][Mh_AN][j][k].r * OLP[3][Mc_AN][h_AN][i][k];

		Im00x += NC_v_eff[0][0][Mh_AN][j][k].i * OLP[1][Mc_AN][h_AN][i][k];
		Im00y += NC_v_eff[0][0][Mh_AN][j][k].i * OLP[2][Mc_AN][h_AN][i][k];
		Im00z += NC_v_eff[0][0][Mh_AN][j][k].i * OLP[3][Mc_AN][h_AN][i][k];

		Im11x += NC_v_eff[1][1][Mh_AN][j][k].i * OLP[1][Mc_AN][h_AN][i][k];
		Im11y += NC_v_eff[1][1][Mh_AN][j][k].i * OLP[2][Mc_AN][h_AN][i][k];
		Im11z += NC_v_eff[1][1][Mh_AN][j][k].i * OLP[3][Mc_AN][h_AN][i][k];

		Im01x += NC_v_eff[0][1][Mh_AN][j][k].i * OLP[1][Mc_AN][h_AN][i][k];
		Im01y += NC_v_eff[0][1][Mh_AN][j][k].i * OLP[2][Mc_AN][h_AN][i][k];
		Im01z += NC_v_eff[0][1][Mh_AN][j][k].i * OLP[3][Mc_AN][h_AN][i][k];

	      }

	      for (k=0; k<Spe_Total_NO[Cwan]; k++){

		Re00x += NC_v_eff[0][0][Mc_AN][k][i].r * OLP[1][Mc_AN][h_AN][k][j];
		Re00y += NC_v_eff[0][0][Mc_AN][k][i].r * OLP[2][Mc_AN][h_AN][k][j];
		Re00z += NC_v_eff[0][0][Mc_AN][k][i].r * OLP[3][Mc_AN][h_AN][k][j];

		Re11x += NC_v_eff[1][1][Mc_AN][k][i].r * OLP[1][Mc_AN][h_AN][k][j];
		Re11y += NC_v_eff[1][1][Mc_AN][k][i].r * OLP[2][Mc_AN][h_AN][k][j];
		Re11z += NC_v_eff[1][1][Mc_AN][k][i].r * OLP[3][Mc_AN][h_AN][k][j];

		Re01x += NC_v_eff[0][1][Mc_AN][k][i].r * OLP[1][Mc_AN][h_AN][k][j];
		Re01y += NC_v_eff[0][1][Mc_AN][k][i].r * OLP[2][Mc_AN][h_AN][k][j];
		Re01z += NC_v_eff[0][1][Mc_AN][k][i].r * OLP[3][Mc_AN][h_AN][k][j];

		Im00x += NC_v_eff[0][0][Mc_AN][k][i].i * OLP[1][Mc_AN][h_AN][k][j];
		Im00y += NC_v_eff[0][0][Mc_AN][k][i].i * OLP[2][Mc_AN][h_AN][k][j];
		Im00z += NC_v_eff[0][0][Mc_AN][k][i].i * OLP[3][Mc_AN][h_AN][k][j];

		Im11x += NC_v_eff[1][1][Mc_AN][k][i].i * OLP[1][Mc_AN][h_AN][k][j];
		Im11y += NC_v_eff[1][1][Mc_AN][k][i].i * OLP[2][Mc_AN][h_AN][k][j];
		Im11z += NC_v_eff[1][1][Mc_AN][k][i].i * OLP[3][Mc_AN][h_AN][k][j];

		Im01x += NC_v_eff[0][1][Mc_AN][k][i].i * OLP[1][Mc_AN][h_AN][k][j];
		Im01y += NC_v_eff[0][1][Mc_AN][k][i].i * OLP[2][Mc_AN][h_AN][k][j];
		Im01z += NC_v_eff[0][1][Mc_AN][k][i].i * OLP[3][Mc_AN][h_AN][k][j];

	      }

	      dx =      Re00x*CDM0[0][Mh_AN][kl][j][i]
                  +     Re11x*CDM0[1][Mh_AN][kl][j][i]
                  + 2.0*Re01x*CDM0[2][Mh_AN][kl][j][i]
                  -     Im00x*iDM0[0][Mh_AN][kl][j][i]
                  -     Im11x*iDM0[1][Mh_AN][kl][j][i]
                  - 2.0*Im01x*CDM0[3][Mh_AN][kl][j][i];

	      dy =      Re00y*CDM0[0][Mh_AN][kl][j][i]
                  +     Re11y*CDM0[1][Mh_AN][kl][j][i]
                  + 2.0*Re01y*CDM0[2][Mh_AN][kl][j][i]
                  -     Im00y*iDM0[0][Mh_AN][kl][j][i]
                  -     Im11y*iDM0[1][Mh_AN][kl][j][i]
                  - 2.0*Im01y*CDM0[3][Mh_AN][kl][j][i];

	      dz =      Re00z*CDM0[0][Mh_AN][kl][j][i]
                  +     Re11z*CDM0[1][Mh_AN][kl][j][i]
                  + 2.0*Re01z*CDM0[2][Mh_AN][kl][j][i]
                  -     Im00z*iDM0[0][Mh_AN][kl][j][i]
                  -     Im11z*iDM0[1][Mh_AN][kl][j][i]
                  - 2.0*Im01z*CDM0[3][Mh_AN][kl][j][i];

	      Fx[Mc_AN] += 0.5*dx;
	      Fy[Mc_AN] += 0.5*dy;
	      Fz[Mc_AN] += 0.5*dz;

	    }
	  }
	}

	dtime(&Etime_atom);
	time_per_atom[Gc_AN] += Etime_atom - Stime_atom;
      }
    }

    /****************************************************
      add the contribution
    ****************************************************/

    for (Mc_AN=1; Mc_AN<=Matomnum; Mc_AN++){

      Gc_AN = M2G[Mc_AN];

      Gxyz[Gc_AN][17] += Fx[Mc_AN];
      Gxyz[Gc_AN][18] += Fy[Mc_AN];
      Gxyz[Gc_AN][19] += Fz[Mc_AN];

      Report_Force_Term("LDA_U_dual", myid, Mc_AN, Fx[Mc_AN], Fy[Mc_AN], Fz[Mc_AN]);
    }

  } /* if ( (Hub_U_switch==1 || 1<=Constraint_NCS_switch || Zeeman_NCS_switch==1 || Zeeman_NCO_switch==1)
       && F_U_flag==1 && Hub_U_occupation==2) */

  /****************************************************
                 Force arising from HNL
  ****************************************************/

  stime = OpenMX_StartTimer(0);
  Projector_Derivatives(NONLOCAL_PROJECTOR, density, NULL);
  OpenMX_StopTimer(PROFILE_FORCE_NONLOCAL, stime, 0);

  /****************************************************
        Force arising from the penalty functional
        to create a core hole
  ****************************************************/

  if (core_hole_state_flag==1){
    stime = OpenMX_StartTimer(0);
    Projector_Derivatives(CORE_PROJECTOR, density, NULL);
    OpenMX_StopTimer(PROFILE_FORCE_COREHOLE, stime, 0);
  }

  /****************************************************
   freeing of arrays:
  ****************************************************/

  if (needs_local_gradient && SpinP_switch!=3){

    Free_Real_Orbitals(HUx);
  }

  free(Fx);

  Free_Force_Density(density);

  /* for time */

  force_barrier();
  dtime(&TEtime);
  OpenMX_ProfileMemory(PROFILE_FORCE_END);
  time0 = TEtime - TStime;

  return time0;
}

void Force4()
{
  /****************************************************
                      #4 of Force

                      n * dVNA/dx
  ****************************************************/

  int Mc_AN,Gc_AN,Cwan,Hwan,NO0,NO1;
  int i,j,k,Nc,Nh,GNc,GRc,MNc;
  int h_AN,Gh_AN,Mh_AN,Rnh,spin,Nog;
  double sum,tmp0,r,dx,dy,dz;
  double dvx,dvy,dvz;
  double sumx,sumy,sumz;
  double x,y,z,den;
  double Cxyz[4];

  /**********************************************************
              main loop for calculation of force #4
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
    }

    Gxyz[Gc_AN][17] += sumx*GridVol;
    Gxyz[Gc_AN][18] += sumy*GridVol;
    Gxyz[Gc_AN][19] += sumz*GridVol;


  }
}





void Core_Gradient(int where_flag,
          int Mc_AN, int h_AN, int q_AN,
          double *****OLP1,
          SpinOrbitalBlock Hx, SpinOrbitalBlock Hy, SpinOrbitalBlock Hz)
{
  int i,j,k,m,n,l,kg,kan,so,deri_kind,L;
  int ig,ian,jg,jan,kl,kl1,kl2,mul;
  int wakg,l1,l2,l3,Gc_AN,Mi_AN,Mi_AN2,Mj_AN,Mj_AN2;
  int Rni,Rnj,somax,apply_flag,target_spin;
  double **penalty;
  double penalty_value;
  double PF[2],sumx[2],sumy[2],sumz[2],ene,dmp,deri_dmp;
  double tmpx,tmpy,tmpz,tmp,r;
  double x0,y0,z0,x1,y1,z1,dx,dy,dz;
  double rcuti,rcutj,rcut;
  double PFp,PFm,ene_p,ene_m;
  dcomplex sumx0,sumy0,sumz0;
  dcomplex sumx1,sumy1,sumz1;
  dcomplex sumx2,sumy2,sumz2;

  /****************************************************
   start calc.
  ****************************************************/

  /* set penalty */

  penalty_value = base_core_hole_penalty_value - core_hole_state_ev;

  penalty = (double**)malloc(sizeof(double*)*2);
  for (i=0; i<2; i++){
    penalty[i] = (double*)malloc(sizeof(double)*List_YOUSO[7]);
  }

  wakg = WhatSpecies[Core_Hole_Atom];

  /* set penalty */

  if (VPS_j_dependency[wakg]==0){

    for (i=0; i<Spe_Total_NO[wakg]; i++){
      penalty[0][i] = 0.0;
      penalty[1][i] = 0.0;
    }

    L = 0;
    for (l=0; l<=Spe_MaxL_Basis[wakg]; l++){
      for (mul=0; mul<Spe_Num_Basis[wakg][l]; mul++){

        apply_flag = 0;

	if      ((strcmp(Core_Hole_Orbital,"s")==0) && l==0 && mul==0) {

	  if (Core_Hole_J==1) target_spin = 0;
	  else                target_spin = 1;

          apply_flag = 1;
        }

	else if ((strcmp(Core_Hole_Orbital,"p")==0) && l==1 && mul==0) {

	  if (Core_Hole_J<=3) target_spin = 0;
	  else                target_spin = 1;

          apply_flag = 1;
	}

	else if ((strcmp(Core_Hole_Orbital,"d")==0) && l==2 && mul==0) {

	  if (Core_Hole_J<=5) target_spin = 0;
	  else                target_spin = 1;

          apply_flag = 1;
	}

        else if ((strcmp(Core_Hole_Orbital,"f")==0) && l==3 && mul==0) {

	  if (Core_Hole_J<=7) target_spin = 0;
	  else                target_spin = 1;

          apply_flag = 1;
	}

	/* set the penalty into all the states speficied by l and mul */

	if (apply_flag==1 && Core_Hole_J==0){
	  for (i=0; i<(2*l+1); i++){
	    penalty[0][L+i] = penalty_value;
	    penalty[1][L+i] = penalty_value;
	  }
	}

	/* set the penalty into one of the states speficied by l and mul */

	else if (apply_flag==1){
	  penalty[target_spin][L+(Core_Hole_J-1) % (2*l+1)] = penalty_value;
	}

	/* increment of L */

        L += 2*l+1;
      }
    }
  }

  /* get information of relevant atoms */

  Gc_AN = M2G[Mc_AN];
  ig = natn[Gc_AN][h_AN];
  Rni = ncn[Gc_AN][h_AN];
  Mi_AN = F_G2M[ig];
  ian = Spe_Total_CNO[WhatSpecies[ig]];
  rcuti = Spe_Atom_Cut1[WhatSpecies[ig]];

  jg = natn[Gc_AN][q_AN];
  Rnj = ncn[Gc_AN][q_AN];
  Mj_AN = F_G2M[jg];
  jan = Spe_Total_CNO[WhatSpecies[jg]];
  rcutj = Spe_Atom_Cut1[WhatSpecies[jg]];

  rcut = rcuti + rcutj;
  kl = RMI1[Mc_AN][h_AN][q_AN];
  dmp = dampingF(rcut,Dis[ig][kl]);

  for (so=0; so<3; so++){
    for (i=0; i<List_YOUSO[7]; i++){
      for (j=0; j<List_YOUSO[7]; j++){
	Hx[so][i][j] = Complex(0.0,0.0);
	Hy[so][i][j] = Complex(0.0,0.0);
	Hz[so][i][j] = Complex(0.0,0.0);
      }
    }
  }

  if (h_AN==0){

    /****************************************************
                          dH*ep*H
    ****************************************************/

    for (k=0; k<=FNAN[Gc_AN]; k++){

      kg = natn[Gc_AN][k];
      wakg = WhatSpecies[kg];
      kan = Spe_Total_CNO[wakg];
      kl = RMI1[Mc_AN][q_AN][k];

      /****************************************************
                   l-dependent non-local part
      ****************************************************/

      if (0<=kl && VPS_j_dependency[wakg]==0 && where_flag==0){

        if (Mj_AN<=Matomnum) Mj_AN2 = Mj_AN;
        else                 Mj_AN2 = Matomnum + 1;

        if (kg==Core_Hole_Atom){

	  /* calculate the multiplication */

	  for (m=0; m<ian; m++){
	    for (n=0; n<jan; n++){

	      sumx[0] = 0.0; sumx[1] = 0.0;
	      sumy[0] = 0.0; sumy[1] = 0.0;
	      sumz[0] = 0.0; sumz[1] = 0.0;

	      for (i=0; i<Spe_Total_CNO[wakg]; i++){
		sumx[0] += penalty[0][i]*OLP1[1][Mc_AN][k][m][i]*OLP1[0][Mj_AN2][kl][n][i];
		sumy[0] += penalty[0][i]*OLP1[2][Mc_AN][k][m][i]*OLP1[0][Mj_AN2][kl][n][i];
		sumz[0] += penalty[0][i]*OLP1[3][Mc_AN][k][m][i]*OLP1[0][Mj_AN2][kl][n][i];

		sumx[1] += penalty[1][i]*OLP1[1][Mc_AN][k][m][i]*OLP1[0][Mj_AN2][kl][n][i];
		sumy[1] += penalty[1][i]*OLP1[2][Mc_AN][k][m][i]*OLP1[0][Mj_AN2][kl][n][i];
		sumz[1] += penalty[1][i]*OLP1[3][Mc_AN][k][m][i]*OLP1[0][Mj_AN2][kl][n][i];
	      }

	      Hx[0][m][n].r += sumx[0];
	      Hy[0][m][n].r += sumy[0];
	      Hz[0][m][n].r += sumz[0];

	      Hx[1][m][n].r += sumx[1];
	      Hy[1][m][n].r += sumy[1];
	      Hz[1][m][n].r += sumz[1];

	    } /* n */
	  } /* m */

	} /* if (kg==Core_Hole_Atom) */

      } /* if */

      /****************************************************
                   j-dependent non-local part
      ****************************************************/

      else if ( 0<=kl && VPS_j_dependency[wakg]==1 && where_flag==0 ){

        if (Mj_AN<=Matomnum) Mj_AN2 = Mj_AN;
        else                 Mj_AN2 = Matomnum + 1;

	for (m=0; m<ian; m++){
	  for (n=0; n<jan; n++){

            sumx0 = Complex(0.0,0.0); sumy0 = Complex(0.0,0.0); sumz0 = Complex(0.0,0.0);
            sumx1 = Complex(0.0,0.0); sumy1 = Complex(0.0,0.0); sumz1 = Complex(0.0,0.0);
            sumx2 = Complex(0.0,0.0); sumy2 = Complex(0.0,0.0); sumz2 = Complex(0.0,0.0);

            dHCH_SO( &sumx0.r,&sumx0.i, &sumy0.r,&sumy0.i, &sumz0.r,&sumz0.i,
                     &sumx1.r,&sumx1.i, &sumy1.r,&sumy1.i, &sumz1.r,&sumz1.i,
                     &sumx2.r,&sumx2.i, &sumy2.r,&sumy2.i, &sumz2.r,&sumz2.i,
                     1.0,
                     Mc_AN ,k, m,
                     Mj_AN2,kl,n,
                     kg, wakg,
                     penalty_value,
                     OLP1 );

            if (q_AN==0){

              dHCH_SO( &sumx0.r,&sumx0.i, &sumy0.r,&sumy0.i, &sumz0.r,&sumz0.i,
                       &sumx1.r,&sumx1.i, &sumy1.r,&sumy1.i, &sumz1.r,&sumz1.i,
                       &sumx2.r,&sumx2.i, &sumy2.r,&sumy2.i, &sumz2.r,&sumz2.i,
                       -1.0,
                       Mj_AN2, kl,n,
                       Mc_AN ,k, m,
                       kg, wakg,
                       penalty_value,
                       OLP1 );
	    }

	    Hx[0][m][n].r += sumx0.r;     /* up-up */
	    Hy[0][m][n].r += sumy0.r;     /* up-up */
	    Hz[0][m][n].r += sumz0.r;     /* up-up */

	    Hx[1][m][n].r += sumx1.r;     /* dn-dn */
	    Hy[1][m][n].r += sumy1.r;     /* dn-dn */
	    Hz[1][m][n].r += sumz1.r;     /* dn-dn */

	    Hx[2][m][n].r += sumx2.r;     /* up-dn */
	    Hy[2][m][n].r += sumy2.r;     /* up-dn */
	    Hz[2][m][n].r += sumz2.r;     /* up-dn */

	    Hx[0][m][n].i += sumx0.i;     /* up-up */
	    Hy[0][m][n].i += sumy0.i;     /* up-up */
	    Hz[0][m][n].i += sumz0.i;     /* up-up */

	    Hx[1][m][n].i += sumx1.i;     /* dn-dn */
	    Hy[1][m][n].i += sumy1.i;     /* dn-dn */
	    Hz[1][m][n].i += sumz1.i;     /* dn-dn */

	    Hx[2][m][n].i += sumx2.i;     /* up-dn */
	    Hy[2][m][n].i += sumy2.i;     /* up-dn */
	    Hz[2][m][n].i += sumz2.i;     /* up-dn */

	  }
	}
      }

    } /* k */

    /****************************************************
                           H*ep*dH
    ****************************************************/

    /* h_AN==0 && q_AN==0 */

    if (q_AN==0 && !VPS_j_dependency[WhatSpecies[Core_Hole_Atom]]){

      for (m=0; m<ian; m++){
        for (n=m; n<jan; n++){

          tmpx = Hx[0][m][n].r + Hx[0][n][m].r;
          Hx[0][m][n].r = tmpx;
          Hx[0][n][m].r = tmpx;

          tmpy = Hy[0][m][n].r + Hy[0][n][m].r;
          Hy[0][m][n].r = tmpy;
          Hy[0][n][m].r = tmpy;

          tmpz = Hz[0][m][n].r + Hz[0][n][m].r;
          Hz[0][m][n].r = tmpz;
          Hz[0][n][m].r = tmpz;

          tmpx = Hx[1][m][n].r + Hx[1][n][m].r;
          Hx[1][m][n].r = tmpx;
          Hx[1][n][m].r = tmpx;

          tmpy = Hy[1][m][n].r + Hy[1][n][m].r;
          Hy[1][m][n].r = tmpy;
          Hy[1][n][m].r = tmpy;

          tmpz = Hz[1][m][n].r + Hz[1][n][m].r;
          Hz[1][m][n].r = tmpz;
          Hz[1][n][m].r = tmpz;
        }
      }
    }

    else if (where_flag==1){

      kg = natn[Gc_AN][0];
      wakg = WhatSpecies[kg];
      kan = Spe_Total_VPS_Pro[wakg];
      kl = RMI1[Mc_AN][q_AN][0];

      /****************************************************
                   l-dependent non-local part
      ****************************************************/

      if (VPS_j_dependency[wakg]==0){

	if (Mj_AN<=Matomnum){
	  Mj_AN2 = Mj_AN;
	  kl2 = RMI1[Mc_AN][q_AN][0];
	}
	else{
          Mj_AN2 = Matomnum + 1;
	  kl2 = RMI1[Mc_AN][0][q_AN];
	}

        if (kg==Core_Hole_Atom){

	  /* calculate the multiplication */

	  for (m=0; m<ian; m++){
	    for (n=0; n<jan; n++){

	      sumx[0] = 0.0; sumx[1] = 0.0;
	      sumy[0] = 0.0; sumy[1] = 0.0;
	      sumz[0] = 0.0; sumz[1] = 0.0;

	      for (i=0; i<Spe_Total_CNO[wakg]; i++){
		sumx[0] -= penalty[0][i]*OLP1[0][Mc_AN][0][m][i]*OLP1[1][Mj_AN2][kl2][n][i];
		sumy[0] -= penalty[0][i]*OLP1[0][Mc_AN][0][m][i]*OLP1[2][Mj_AN2][kl2][n][i];
		sumz[0] -= penalty[0][i]*OLP1[0][Mc_AN][0][m][i]*OLP1[3][Mj_AN2][kl2][n][i];

		sumx[1] -= penalty[1][i]*OLP1[0][Mc_AN][0][m][i]*OLP1[1][Mj_AN2][kl2][n][i];
		sumy[1] -= penalty[1][i]*OLP1[0][Mc_AN][0][m][i]*OLP1[2][Mj_AN2][kl2][n][i];
		sumz[1] -= penalty[1][i]*OLP1[0][Mc_AN][0][m][i]*OLP1[3][Mj_AN2][kl2][n][i];
	      }

	      Hx[0][m][n].r += sumx[0];
	      Hy[0][m][n].r += sumy[0];
	      Hz[0][m][n].r += sumz[0];

	      Hx[1][m][n].r += sumx[1];
	      Hy[1][m][n].r += sumy[1];
	      Hz[1][m][n].r += sumz[1];
	    }
	  }

	} /* if (kg==Core_Hole_Atom) */
      }

      /****************************************************
                   j-dependent non-local part
      ****************************************************/

      else if ( VPS_j_dependency[wakg]==1 ){

	if (Mj_AN<=Matomnum){
	  Mj_AN2 = Mj_AN;
	  kl2 = RMI1[Mc_AN][q_AN][0];
	}
	else{
          Mj_AN2 = Matomnum + 1;
	  kl2 = RMI1[Mc_AN][0][q_AN];
	}

	for (m=0; m<ian; m++){
	  for (n=0; n<jan; n++){

	    sumx0 = Complex(0.0,0.0);  sumy0 = Complex(0.0,0.0);  sumz0 = Complex(0.0,0.0);
	    sumx1 = Complex(0.0,0.0);  sumy1 = Complex(0.0,0.0);  sumz1 = Complex(0.0,0.0);
	    sumx2 = Complex(0.0,0.0);  sumy2 = Complex(0.0,0.0);  sumz2 = Complex(0.0,0.0);

            /* 1 */

            dHCH_SO( &sumx0.r,&sumx0.i, &sumy0.r,&sumy0.i, &sumz0.r,&sumz0.i,
                     &sumx1.r,&sumx1.i, &sumy1.r,&sumy1.i, &sumz1.r,&sumz1.i,
                     &sumx2.r,&sumx2.i, &sumy2.r,&sumy2.i, &sumz2.r,&sumz2.i,
                     -1.0,
                     Mj_AN2,kl2,n,
                     Mc_AN, 0,  m,
                     kg, wakg,
                     -penalty_value,
                     OLP1 );

	    Hx[0][m][n].r += sumx0.r;     /* up-up */
	    Hy[0][m][n].r += sumy0.r;     /* up-up */
	    Hz[0][m][n].r += sumz0.r;     /* up-up */

	    Hx[1][m][n].r += sumx1.r;     /* dn-dn */
	    Hy[1][m][n].r += sumy1.r;     /* dn-dn */
	    Hz[1][m][n].r += sumz1.r;     /* dn-dn */

	    Hx[2][m][n].r += sumx2.r;     /* up-dn */
	    Hy[2][m][n].r += sumy2.r;     /* up-dn */
	    Hz[2][m][n].r += sumz2.r;     /* up-dn */

	    Hx[0][m][n].i += sumx0.i;     /* up-up */
	    Hy[0][m][n].i += sumy0.i;     /* up-up */
	    Hz[0][m][n].i += sumz0.i;     /* up-up */

	    Hx[1][m][n].i += sumx1.i;     /* dn-dn */
	    Hy[1][m][n].i += sumy1.i;     /* dn-dn */
	    Hz[1][m][n].i += sumz1.i;     /* dn-dn */

	    Hx[2][m][n].i += sumx2.i;     /* up-dn */
	    Hy[2][m][n].i += sumy2.i;     /* up-dn */
	    Hz[2][m][n].i += sumz2.i;     /* up-dn */

	  }
	}
      }

    }

  } /* if (h_AN==0) */


  else if (where_flag==0){

    /****************************************************
       H*ep*dH

       if (h_AN!=0 && where_flag==0)
       This happens
       only if
       ( SpinP_switch==3
         &&
         (SO_switch==1 || (Hub_U_switch==1 && F_U_flag==1)
           || 1<=Constraint_NCS_switch || Zeeman_NCS_switch==1
           || Zeeman_NCO_switch==1)
         &&
         q_AN==0
       )
    ****************************************************/

    for (k=0; k<=FNAN[Gc_AN]; k++){

      kg = natn[Gc_AN][k];
      wakg = WhatSpecies[kg];
      kan = Spe_Total_VPS_Pro[wakg];
      kl = RMI1[Mc_AN][h_AN][k];

      if (Mi_AN<=Matomnum) Mi_AN2 = Mi_AN;
      else                 Mi_AN2 = Matomnum + 1;

      if (0<=kl && VPS_j_dependency[wakg]==1){

	for (m=0; m<ian; m++){
	  for (n=0; n<jan; n++){

	    sumx0 = Complex(0.0,0.0);  sumy0 = Complex(0.0,0.0);  sumz0 = Complex(0.0,0.0);
	    sumx1 = Complex(0.0,0.0);  sumy1 = Complex(0.0,0.0);  sumz1 = Complex(0.0,0.0);
	    sumx2 = Complex(0.0,0.0);  sumy2 = Complex(0.0,0.0);  sumz2 = Complex(0.0,0.0);

            dHCH_SO( &sumx0.r,&sumx0.i, &sumy0.r,&sumy0.i, &sumz0.r,&sumz0.i,
                     &sumx1.r,&sumx1.i, &sumy1.r,&sumy1.i, &sumz1.r,&sumz1.i,
                     &sumx2.r,&sumx2.i, &sumy2.r,&sumy2.i, &sumz2.r,&sumz2.i,
                     -1.0,
                     Mj_AN,  k,  n,
                     Mi_AN2, kl, m,
                     kg, wakg,
                     penalty_value,
                     OLP1 );

	    Hx[0][m][n].r += sumx0.r;     /* up-up */
	    Hy[0][m][n].r += sumy0.r;     /* up-up */
	    Hz[0][m][n].r += sumz0.r;     /* up-up */

	    Hx[1][m][n].r += sumx1.r;     /* dn-dn */
	    Hy[1][m][n].r += sumy1.r;     /* dn-dn */
	    Hz[1][m][n].r += sumz1.r;     /* dn-dn */

	    Hx[2][m][n].r += sumx2.r;     /* up-dn */
	    Hy[2][m][n].r += sumy2.r;     /* up-dn */
	    Hz[2][m][n].r += sumz2.r;     /* up-dn */

	    Hx[0][m][n].i += sumx0.i;     /* up-up */
	    Hy[0][m][n].i += sumy0.i;     /* up-up */
	    Hz[0][m][n].i += sumz0.i;     /* up-up */

	    Hx[1][m][n].i += sumx1.i;     /* dn-dn */
	    Hy[1][m][n].i += sumy1.i;     /* dn-dn */
	    Hz[1][m][n].i += sumz1.i;     /* dn-dn */

	    Hx[2][m][n].i += sumx2.i;     /* up-dn */
	    Hy[2][m][n].i += sumy2.i;     /* up-dn */
	    Hz[2][m][n].i += sumz2.i;     /* up-dn */

	  }
	}
      }

    }

  }

  /* if (h_AN!=0 && where_flag==1) */

  else {

    /****************************************************
                           dH*ep*H
    ****************************************************/

    kg = natn[Gc_AN][0];
    wakg = WhatSpecies[kg];
    kan = Spe_Total_VPS_Pro[wakg];
    kl1 = RMI1[Mc_AN][0][h_AN];
    kl2 = RMI1[Mc_AN][0][q_AN];

    /****************************************************
                   l-dependent non-local part
    ****************************************************/

    if (VPS_j_dependency[wakg]==0){

      if (kg==Core_Hole_Atom){

	/* calculate the multiplication */

	for (m=0; m<ian; m++){
	  for (n=0; n<jan; n++){

	    sumx[0] = 0.0; sumx[1] = 0.0;
	    sumy[0] = 0.0; sumy[1] = 0.0;
	    sumz[0] = 0.0; sumz[1] = 0.0;

	    for (i=0; i<Spe_Total_CNO[wakg]; i++){

	      sumx[0] -= penalty[0][i]*OLP1[1][Matomnum+1][kl1][m][i]*OLP1[0][Matomnum+1][kl2][n][i];
	      sumy[0] -= penalty[0][i]*OLP1[2][Matomnum+1][kl1][m][i]*OLP1[0][Matomnum+1][kl2][n][i];
	      sumz[0] -= penalty[0][i]*OLP1[3][Matomnum+1][kl1][m][i]*OLP1[0][Matomnum+1][kl2][n][i];

	      sumx[1] -= penalty[1][i]*OLP1[1][Matomnum+1][kl1][m][i]*OLP1[0][Matomnum+1][kl2][n][i];
	      sumy[1] -= penalty[1][i]*OLP1[2][Matomnum+1][kl1][m][i]*OLP1[0][Matomnum+1][kl2][n][i];
	      sumz[1] -= penalty[1][i]*OLP1[3][Matomnum+1][kl1][m][i]*OLP1[0][Matomnum+1][kl2][n][i];
	    }

	    Hx[0][m][n].r = sumx[0];
	    Hy[0][m][n].r = sumy[0];
	    Hz[0][m][n].r = sumz[0];

	    Hx[1][m][n].r = sumx[1];
	    Hy[1][m][n].r = sumy[1];
	    Hz[1][m][n].r = sumz[1];

            Hx[2][m][n].r = 0.0;
            Hy[2][m][n].r = 0.0;
            Hz[2][m][n].r = 0.0;

	    Hx[0][m][n].i = 0.0;
	    Hy[0][m][n].i = 0.0;
	    Hz[0][m][n].i = 0.0;

	    Hx[1][m][n].i = 0.0;
	    Hy[1][m][n].i = 0.0;
	    Hz[1][m][n].i = 0.0;

	    Hx[2][m][n].i = 0.0;
	    Hy[2][m][n].i = 0.0;
	    Hz[2][m][n].i = 0.0;

	  }
	}
      }
    }

    /****************************************************
                 j-dependent non-local part
    ****************************************************/

    else if ( VPS_j_dependency[wakg]==1 ){

      for (m=0; m<ian; m++){
	for (n=0; n<jan; n++){

	  sumx0 = Complex(0.0,0.0);  sumy0 = Complex(0.0,0.0);  sumz0 = Complex(0.0,0.0);
	  sumx1 = Complex(0.0,0.0);  sumy1 = Complex(0.0,0.0);  sumz1 = Complex(0.0,0.0);
	  sumx2 = Complex(0.0,0.0);  sumy2 = Complex(0.0,0.0);  sumz2 = Complex(0.0,0.0);

          /* 2 */

          dHCH_SO( &sumx0.r,&sumx0.i, &sumy0.r,&sumy0.i, &sumz0.r,&sumz0.i,
                   &sumx1.r,&sumx1.i, &sumy1.r,&sumy1.i, &sumz1.r,&sumz1.i,
                   &sumx2.r,&sumx2.i, &sumy2.r,&sumy2.i, &sumz2.r,&sumz2.i,
		   1.0,
		   Matomnum+1, kl1,m,
		   Matomnum+1, kl2,n,
		   kg, wakg,
		   -penalty_value,
		   OLP1 );

	  Hx[0][m][n].r = sumx0.r;     /* up-up */
	  Hy[0][m][n].r = sumy0.r;     /* up-up */
	  Hz[0][m][n].r = sumz0.r;     /* up-up */

	  Hx[1][m][n].r = sumx1.r;     /* dn-dn */
	  Hy[1][m][n].r = sumy1.r;     /* dn-dn */
	  Hz[1][m][n].r = sumz1.r;     /* dn-dn */

	  Hx[2][m][n].r = sumx2.r;     /* up-dn */
	  Hy[2][m][n].r = sumy2.r;     /* up-dn */
	  Hz[2][m][n].r = sumz2.r;     /* up-dn */

	  Hx[0][m][n].i = sumx0.i;     /* up-up */
	  Hy[0][m][n].i = sumy0.i;     /* up-up */
	  Hz[0][m][n].i = sumz0.i;     /* up-up */

	  Hx[1][m][n].i = sumx1.i;     /* dn-dn */
	  Hy[1][m][n].i = sumy1.i;     /* dn-dn */
	  Hz[1][m][n].i = sumz1.i;     /* dn-dn */

	  Hx[2][m][n].i = sumx2.i;     /* up-dn */
	  Hy[2][m][n].i = sumy2.i;     /* up-dn */
	  Hz[2][m][n].i = sumz2.i;     /* up-dn */

	}
      }
    }

    /****************************************************
                           H*ep*dH
    ****************************************************/

    if (q_AN!=0) {

      kg = natn[Gc_AN][0];
      wakg = WhatSpecies[kg];
      kan = Spe_Total_VPS_Pro[wakg];
      kl1 = RMI1[Mc_AN][0][h_AN];
      kl2 = RMI1[Mc_AN][0][q_AN];

      /****************************************************
                     l-dependent non-local part
      ****************************************************/

      if (VPS_j_dependency[wakg]==0){

        if (kg==Core_Hole_Atom){

          /* calculate the multiplication */

	  for (m=0; m<ian; m++){
	    for (n=0; n<jan; n++){

	      sumx[0] = 0.0; sumx[1] = 0.0;
	      sumy[0] = 0.0; sumy[1] = 0.0;
	      sumz[0] = 0.0; sumz[1] = 0.0;

              for (i=0; i<Spe_Total_CNO[wakg]; i++){

		sumx[0] -= penalty[0][i]*OLP1[0][Matomnum+1][kl1][m][i]*OLP1[1][Matomnum+1][kl2][n][i];
		sumy[0] -= penalty[0][i]*OLP1[0][Matomnum+1][kl1][m][i]*OLP1[2][Matomnum+1][kl2][n][i];
		sumz[0] -= penalty[0][i]*OLP1[0][Matomnum+1][kl1][m][i]*OLP1[3][Matomnum+1][kl2][n][i];

		sumx[1] -= penalty[1][i]*OLP1[0][Matomnum+1][kl1][m][i]*OLP1[1][Matomnum+1][kl2][n][i];
		sumy[1] -= penalty[1][i]*OLP1[0][Matomnum+1][kl1][m][i]*OLP1[2][Matomnum+1][kl2][n][i];
		sumz[1] -= penalty[1][i]*OLP1[0][Matomnum+1][kl1][m][i]*OLP1[3][Matomnum+1][kl2][n][i];
	      }

	      Hx[0][m][n].r += sumx[0];
	      Hy[0][m][n].r += sumy[0];
	      Hz[0][m][n].r += sumz[0];

	      Hx[1][m][n].r += sumx[1];
	      Hy[1][m][n].r += sumy[1];
	      Hz[1][m][n].r += sumz[1];
	    }
	  }

	}
      }

      /****************************************************
                    j-dependent non-local part
      ****************************************************/

      else if ( VPS_j_dependency[wakg]==1 ){

	for (m=0; m<ian; m++){
	  for (n=0; n<jan; n++){

	    sumx0 = Complex(0.0,0.0);  sumy0 = Complex(0.0,0.0);  sumz0 = Complex(0.0,0.0);
	    sumx1 = Complex(0.0,0.0);  sumy1 = Complex(0.0,0.0);  sumz1 = Complex(0.0,0.0);
	    sumx2 = Complex(0.0,0.0);  sumy2 = Complex(0.0,0.0);  sumz2 = Complex(0.0,0.0);

            /* 4 */

            dHCH_SO( &sumx0.r,&sumx0.i, &sumy0.r,&sumy0.i, &sumz0.r,&sumz0.i,
                     &sumx1.r,&sumx1.i, &sumy1.r,&sumy1.i, &sumz1.r,&sumz1.i,
                     &sumx2.r,&sumx2.i, &sumy2.r,&sumy2.i, &sumz2.r,&sumz2.i,
		     -1.0,
		     Matomnum+1, kl2,n,
		     Matomnum+1, kl1,m,
		     kg, wakg,
		     -penalty_value,
		     OLP1 );

	    Hx[0][m][n].r += sumx0.r;     /* up-up */
	    Hy[0][m][n].r += sumy0.r;     /* up-up */
	    Hz[0][m][n].r += sumz0.r;     /* up-up */

	    Hx[1][m][n].r += sumx1.r;     /* dn-dn */
	    Hy[1][m][n].r += sumy1.r;     /* dn-dn */
	    Hz[1][m][n].r += sumz1.r;     /* dn-dn */

	    Hx[2][m][n].r += sumx2.r;     /* up-dn */
	    Hy[2][m][n].r += sumy2.r;     /* up-dn */
	    Hz[2][m][n].r += sumz2.r;     /* up-dn */

	    Hx[0][m][n].i += sumx0.i;     /* up-up */
	    Hy[0][m][n].i += sumy0.i;     /* up-up */
	    Hz[0][m][n].i += sumz0.i;     /* up-up */

	    Hx[1][m][n].i += sumx1.i;     /* dn-dn */
	    Hy[1][m][n].i += sumy1.i;     /* dn-dn */
	    Hz[1][m][n].i += sumz1.i;     /* dn-dn */

	    Hx[2][m][n].i += sumx2.i;     /* up-dn */
	    Hy[2][m][n].i += sumy2.i;     /* up-dn */
	    Hz[2][m][n].i += sumz2.i;     /* up-dn */

	  }
	}
      }

    }

  } /* else */

  /****************************************************
               contribution by dampingF
  ****************************************************/

  /* Qij * dH/dx  */

  for (so=0; so<3; so++){
    for (m=0; m<ian; m++){
      for (n=0; n<jan; n++){

        Hx[so][m][n].r = dmp*Hx[so][m][n].r;
        Hy[so][m][n].r = dmp*Hy[so][m][n].r;
        Hz[so][m][n].r = dmp*Hz[so][m][n].r;

        Hx[so][m][n].i = dmp*Hx[so][m][n].i;
        Hy[so][m][n].i = dmp*Hy[so][m][n].i;
        Hz[so][m][n].i = dmp*Hz[so][m][n].i;
      }
    }
  }

  /* dQij/dx * H */

  if ( (h_AN==0 && q_AN!=0) || (h_AN!=0 && q_AN==0) ){

    if      (h_AN==0)   kl = q_AN;
    else if (q_AN==0)   kl = h_AN;

    if      (SpinP_switch==0) somax = 0;
    else if (SpinP_switch==1) somax = 1;
    else if (SpinP_switch==3) somax = 2;

    r = Dis[Gc_AN][kl];

    if (rcut<=r) {
      deri_dmp = 0.0;
      tmp = 0.0;
    }
    else {
      deri_dmp = deri_dampingF(rcut,r);
      tmp = deri_dmp/dmp;
    }

    x0 = Gxyz[ig][1] + atv[Rni][1];
    y0 = Gxyz[ig][2] + atv[Rni][2];
    z0 = Gxyz[ig][3] + atv[Rni][3];

    x1 = Gxyz[jg][1] + atv[Rnj][1];
    y1 = Gxyz[jg][2] + atv[Rnj][2];
    z1 = Gxyz[jg][3] + atv[Rnj][3];

    /* for empty atoms or finite elemens basis */
    if (r<1.0e-10) r = 1.0e-10;

    if (h_AN==0 && q_AN!=0){
      dx = tmp*(x0-x1)/r;
      dy = tmp*(y0-y1)/r;
      dz = tmp*(z0-z1)/r;
    }

    else if (h_AN!=0 && q_AN==0){
      dx = tmp*(x1-x0)/r;
      dy = tmp*(y1-y0)/r;
      dz = tmp*(z1-z0)/r;
    }

    if (SpinP_switch==0 || SpinP_switch==1){

      if (h_AN==0){
        for (so=0; so<=somax; so++){
	  for (m=0; m<ian; m++){
	    for (n=0; n<jan; n++){
	      Hx[so][m][n].r += HCH[so][Mc_AN][kl][m][n]*dx;
	      Hy[so][m][n].r += HCH[so][Mc_AN][kl][m][n]*dy;
	      Hz[so][m][n].r += HCH[so][Mc_AN][kl][m][n]*dz;
	    }
	  }
        }
      }

      else if (q_AN==0){
        for (so=0; so<=somax; so++){
	  for (m=0; m<ian; m++){
	    for (n=0; n<jan; n++){
	      Hx[so][m][n].r += HCH[so][Mc_AN][kl][n][m]*dx;
	      Hy[so][m][n].r += HCH[so][Mc_AN][kl][n][m]*dy;
	      Hz[so][m][n].r += HCH[so][Mc_AN][kl][n][m]*dz;
	    }
	  }
        }
      }
    }

    else if (SpinP_switch==3){

      if (h_AN==0){
        for (so=0; so<=somax; so++){
	  for (m=0; m<ian; m++){
	    for (n=0; n<jan; n++){
	      Hx[so][m][n].r +=  HCH[so][Mc_AN][kl][m][n]*dx;
	      Hy[so][m][n].r +=  HCH[so][Mc_AN][kl][m][n]*dy;
	      Hz[so][m][n].r +=  HCH[so][Mc_AN][kl][m][n]*dz;
	    }
	  }
        }
      }

      else if (q_AN==0){
        for (so=0; so<=somax; so++){
	  for (m=0; m<ian; m++){
	    for (n=0; n<jan; n++){
	      Hx[so][m][n].r +=  HCH[so][Mc_AN][kl][n][m]*dx;
	      Hy[so][m][n].r +=  HCH[so][Mc_AN][kl][n][m]*dy;
	      Hz[so][m][n].r +=  HCH[so][Mc_AN][kl][n][m]*dz;
	    }
	  }
        }
      }

      if (SO_switch==1){

        if (h_AN==0){
	  for (so=0; so<=somax; so++){
	    for (m=0; m<ian; m++){
	      for (n=0; n<jan; n++){
		Hx[so][m][n].i += iHCH[so][Mc_AN][kl][m][n]*dx;
		Hy[so][m][n].i += iHCH[so][Mc_AN][kl][m][n]*dy;
		Hz[so][m][n].i += iHCH[so][Mc_AN][kl][m][n]*dz;
	      }
	    }
	  }
	}

        else if (q_AN==0){
	  for (so=0; so<=somax; so++){
	    for (m=0; m<ian; m++){
	      for (n=0; n<jan; n++){
		Hx[so][m][n].i += iHCH[so][Mc_AN][kl][n][m]*dx;
		Hy[so][m][n].i += iHCH[so][Mc_AN][kl][n][m]*dy;
		Hz[so][m][n].i += iHCH[so][Mc_AN][kl][n][m]*dz;
	      }
	    }
	  }
	}

      }
    }
  }

  /* freeing of array */

  for (i=0; i<2; i++){
    free(penalty[i]);
  }
  free(penalty);

}





void dHCH_SO(double *sumx0r, double *sumx0i, double *sumy0r, double *sumy0i, double *sumz0r, double *sumz0i,
             double *sumx1r, double *sumx1i, double *sumy1r, double *sumy1i, double *sumz1r, double *sumz1i,
             double *sumx2r, double *sumx2i, double *sumy2r, double *sumy2i, double *sumz2r, double *sumz2i,
             double fugou,
	     int Mc_AN, int k,  int m,
	     int Mj_AN, int kl, int n,
             int kg, int wakg,
             double penalty_value,
	     double *****OLP1)
{
  int L,L2,l,mul,apply_flag;
  double d12_m12,d12_p12;
  double d32_m12,d32_p12,d32_m32,d32_p32;
  double d52_m12,d52_p12,d52_m32,d52_p32,d52_m52,d52_p52;
  double d72_m12,d72_p12,d72_m32,d72_p32,d72_m52,d72_p52,d72_m72,d72_p72;

  if (kg!=Core_Hole_Atom) return;

  /****************************************************
                 set penalty coefficients
  ****************************************************/

  L = 0;
  for (l=0; l<=Spe_MaxL_Basis[wakg]; l++){
    for (mul=0; mul<Spe_Num_Basis[wakg][l]; mul++){

      apply_flag = 0;

      if      ((strcmp(Core_Hole_Orbital,"s")==0) && l==0 && mul==0) {

        L2 = 0;
        apply_flag = 1;
      }

      else if ((strcmp(Core_Hole_Orbital,"p")==0) && l==1 && mul==0) {

        L2 = 2;
        apply_flag = 1;
      }

      else if ((strcmp(Core_Hole_Orbital,"d")==0) && l==2 && mul==0) {

        L2 = 4;
        apply_flag = 1;
      }

      else if ((strcmp(Core_Hole_Orbital,"f")==0) && l==3 && mul==0) {

        L2 = 6;
        apply_flag = 1;
      }

      if (apply_flag==1){

	/****************************************************
                 set coefficients related to penalty
	****************************************************/

	if      (L2==0){

	  if (Core_Hole_J==0){
            /* for Core_Hole_J==0 */
	    d12_p12 = penalty_value;
	    d12_m12 = penalty_value;
	  }

	  else{
            /* for Core_Hole_J!=0 */
	    d12_p12 = penalty_value*(Core_Hole_J==1);
	    d12_m12 = penalty_value*(Core_Hole_J==2);
	  }
	}

	else if (L2==2){

	  if (Core_Hole_J==0){
            /* for Core_Hole_J==0 */
	    d32_p32 = penalty_value/3.0;
	    d32_p12 = penalty_value/3.0;
	    d32_m12 = penalty_value/3.0;
	    d32_m32 = penalty_value/3.0;

	    d12_p12 = penalty_value/3.0;
	    d12_m12 = penalty_value/3.0;
	  }

	  else{
            /* for Core_Hole_J!=0 */
	    d32_p32 = penalty_value/3.0*(Core_Hole_J==1);
	    d32_p12 = penalty_value/3.0*(Core_Hole_J==2);
	    d32_m12 = penalty_value/3.0*(Core_Hole_J==3);
	    d32_m32 = penalty_value/3.0*(Core_Hole_J==4);

	    d12_p12 = penalty_value/3.0*(Core_Hole_J==5);
	    d12_m12 = penalty_value/3.0*(Core_Hole_J==6);
	  }
	}

	else if (L2==4){

	  if (Core_Hole_J==0){
            /* for Core_Hole_J==0 */
	    d52_p52 = penalty_value/5.0;
	    d52_p32 = penalty_value/5.0;
	    d52_p12 = penalty_value/5.0;
	    d52_m12 = penalty_value/5.0;
	    d52_m32 = penalty_value/5.0;
	    d52_m52 = penalty_value/5.0;

	    d32_p32 = penalty_value/5.0;
	    d32_p12 = penalty_value/5.0;
	    d32_m12 = penalty_value/5.0;
	    d32_m32 = penalty_value/5.0;
	  }

	  else{
            /* for Core_Hole_J!=0 */
	    d52_p52 = penalty_value/5.0*(Core_Hole_J==1);
	    d52_p32 = penalty_value/5.0*(Core_Hole_J==2);
	    d52_p12 = penalty_value/5.0*(Core_Hole_J==3);
	    d52_m12 = penalty_value/5.0*(Core_Hole_J==4);
	    d52_m32 = penalty_value/5.0*(Core_Hole_J==5);
	    d52_m52 = penalty_value/5.0*(Core_Hole_J==6);

	    d32_p32 = penalty_value/5.0*(Core_Hole_J==7);
	    d32_p12 = penalty_value/5.0*(Core_Hole_J==8);
	    d32_m12 = penalty_value/5.0*(Core_Hole_J==9);
	    d32_m32 = penalty_value/5.0*(Core_Hole_J==10);
	  }
	}

	else if (L2==6){

	  if (Core_Hole_J==0){
            /* for Core_Hole_J==0 */
	    d72_p72 = penalty_value/7.0;
	    d72_p52 = penalty_value/7.0;
	    d72_p32 = penalty_value/7.0;
	    d72_p12 = penalty_value/7.0;
	    d72_m12 = penalty_value/7.0;
	    d72_m32 = penalty_value/7.0;
	    d72_m52 = penalty_value/7.0;
	    d72_m72 = penalty_value/7.0;

	    d52_p52 = penalty_value/7.0;
	    d52_p32 = penalty_value/7.0;
	    d52_p12 = penalty_value/7.0;
	    d52_m12 = penalty_value/7.0;
	    d52_m32 = penalty_value/7.0;
	    d52_m52 = penalty_value/7.0;
	  }

	  else{
            /* for Core_Hole_J!=0 */
	    d72_p72 = penalty_value/7.0*(Core_Hole_J==1);
	    d72_p52 = penalty_value/7.0*(Core_Hole_J==2);
	    d72_p32 = penalty_value/7.0*(Core_Hole_J==3);
	    d72_p12 = penalty_value/7.0*(Core_Hole_J==4);
	    d72_m12 = penalty_value/7.0*(Core_Hole_J==5);
	    d72_m32 = penalty_value/7.0*(Core_Hole_J==6);
	    d72_m52 = penalty_value/7.0*(Core_Hole_J==7);
	    d72_m72 = penalty_value/7.0*(Core_Hole_J==8);

	    d52_p52 = penalty_value/7.0*(Core_Hole_J==9);
	    d52_p32 = penalty_value/7.0*(Core_Hole_J==10);
	    d52_p12 = penalty_value/7.0*(Core_Hole_J==11);
	    d52_m12 = penalty_value/7.0*(Core_Hole_J==12);
	    d52_m32 = penalty_value/7.0*(Core_Hole_J==13);
	    d52_m52 = penalty_value/7.0*(Core_Hole_J==14);
	  }
	}

	/****************************************************
                  off-diagonal contribution on up-dn
                     for spin non-collinear
	****************************************************/

	if (SpinP_switch==3){

	  /***************
                 p
          ***************/

	  if (L2==2){

            /* real contribution of l+1/2 to off-diagonal up-down matrix */
	    *sumx2r += fugou*(
               d32_m12*OLP1[1][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L+2]
              -d32_p12*OLP1[1][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L  ] );

	    *sumy2r += fugou*(
               d32_m12*OLP1[2][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L+2]
              -d32_p12*OLP1[2][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L  ] );

	    *sumz2r += fugou*(
               d32_m12*OLP1[3][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L+2]
              -d32_p12*OLP1[3][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L  ] );

            /* imaginary contribution of l+1/2 to off-diagonal up-down matrix */
	    *sumx2i += fugou*(
	      -d32_m12*OLP1[1][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+2]
              +d32_p12*OLP1[1][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+1] );

	    *sumx2i += fugou*(
	      -d32_m12*OLP1[2][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+2]
              +d32_p12*OLP1[2][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+1] );

	    *sumx2i += fugou*(
	      -d32_m12*OLP1[3][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+2]
              +d32_p12*OLP1[3][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+1] );

            /* real contribution of l-1/2 for to off-diagonal up-down matrix */
	    *sumx2r -= fugou*(
               d12_m12*OLP1[1][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L+2]
              -d12_p12*OLP1[1][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L  ] );

	    *sumy2r -= fugou*(
               d12_m12*OLP1[2][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L+2]
              -d12_p12*OLP1[2][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L  ] );

	    *sumz2r -= fugou*(
               d12_m12*OLP1[3][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L+2]
              -d12_p12*OLP1[3][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L  ] );

            /* imaginary contribution of l-1/2 to off-diagonal up-down matrix */
	    *sumx2i -= fugou*(
	      -d12_m12*OLP1[1][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+2]
	      +d12_p12*OLP1[1][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+1] );

	    *sumy2i -= fugou*(
	      -d12_m12*OLP1[2][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+2]
	      +d12_p12*OLP1[2][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+1] );

	    *sumz2i -= fugou*(
	      -d12_m12*OLP1[3][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+2]
	      +d12_p12*OLP1[3][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+1] );
	  }

	  /***************
                 d
          ***************/

	  else if (L2==4){

            /* real contribution of l+1/2 to off diagonal up-down matrix */

	    *sumx2r += fugou*(
	      -sqrt(3.0)*d52_p12*OLP1[1][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L+3]
	      +sqrt(3.0)*d52_m12*OLP1[1][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L  ]
	      +d52_m32*OLP1[1][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+3]
	      -d52_p32*OLP1[1][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+1]
	      +d52_m32*OLP1[1][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+4]
	      -d52_p32*OLP1[1][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+2] );

	    *sumy2r += fugou*(
	      -sqrt(3.0)*d52_p12*OLP1[2][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L+3]
	      +sqrt(3.0)*d52_m12*OLP1[2][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L  ]
	      +d52_m32*OLP1[2][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+3]
	      -d52_p32*OLP1[2][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+1]
	      +d52_m32*OLP1[2][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+4]
	      -d52_p32*OLP1[2][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+2] );

	    *sumz2r += fugou*(
	      -sqrt(3.0)*d52_p12*OLP1[3][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L+3]
	      +sqrt(3.0)*d52_m12*OLP1[3][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L  ]
	      +d52_m32*OLP1[3][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+3]
	      -d52_p32*OLP1[3][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+1]
	      +d52_m32*OLP1[3][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+4]
	      -d52_p32*OLP1[3][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+2] );

            /* imaginary contribution of l+1/2 to off diagonal up-down matrix */

	    *sumx2i += fugou*(
	       sqrt(3.0)*d52_p12*OLP1[1][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L+4]
	      -sqrt(3.0)*d52_m12*OLP1[1][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L  ]
	      +d52_m32*OLP1[1][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+4]
	      -d52_p32*OLP1[1][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+1]
	      -d52_m32*OLP1[1][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+3]
	      +d52_p32*OLP1[1][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+2] );

	    *sumy2i += fugou*(
	       sqrt(3.0)*d52_p12*OLP1[2][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L+4]
	      -sqrt(3.0)*d52_m12*OLP1[2][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L  ]
	      +d52_m32*OLP1[2][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+4]
	      -d52_p32*OLP1[2][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+1]
	      -d52_m32*OLP1[2][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+3]
	      +d52_p32*OLP1[2][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+2] );

	    *sumz2i += fugou*(
	       sqrt(3.0)*d52_p12*OLP1[3][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L+4]
	      -sqrt(3.0)*d52_m12*OLP1[3][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L  ]
	      +d52_m32*OLP1[3][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+4]
	      -d52_p32*OLP1[3][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+1]
	      -d52_m32*OLP1[3][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+3]
	      +d52_p32*OLP1[3][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+2] );

            /* real contribution of l-1/2 for to diagonal up-down matrix */

	    *sumx2r -= fugou*(
	      -sqrt(3.0)*d32_p12*OLP1[1][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L+3]
	      +sqrt(3.0)*d32_m12*OLP1[1][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L  ]
	      +d32_m32*OLP1[1][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+3]
	      -d32_p32*OLP1[1][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+1]
	      +d32_m32*OLP1[1][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+4]
	      -d32_p32*OLP1[1][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+2] );

	    *sumy2r -= fugou*(
	      -sqrt(3.0)*d32_p12*OLP1[2][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L+3]
	      +sqrt(3.0)*d32_m12*OLP1[2][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L  ]
	      +d32_m32*OLP1[2][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+3]
	      -d32_p32*OLP1[2][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+1]
	      +d32_m32*OLP1[2][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+4]
	      -d32_p32*OLP1[2][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+2] );

	    *sumz2r -= fugou*(
	      -sqrt(3.0)*d32_p12*OLP1[3][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L+3]
	      +sqrt(3.0)*d32_m12*OLP1[3][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L  ]
	      +d32_m32*OLP1[3][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+3]
	      -d32_p32*OLP1[3][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+1]
	      +d32_m32*OLP1[3][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+4]
	      -d32_p32*OLP1[3][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+2] );

            /* imaginary contribution of l-1/2 to off diagonal up-down matrix */

	    *sumx2i -= fugou*(
               sqrt(3.0)*d32_p12*OLP1[1][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L+4]
	      -sqrt(3.0)*d32_m12*OLP1[1][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L  ]
	      +d32_m32*OLP1[1][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+4]
	      -d32_p32*OLP1[1][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+1]
	      -d32_m32*OLP1[1][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+3]
              +d32_p32*OLP1[1][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+2] );

	    *sumy2i -= fugou*(
               sqrt(3.0)*d32_p12*OLP1[2][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L+4]
	      -sqrt(3.0)*d32_m12*OLP1[2][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L  ]
	      +d32_m32*OLP1[2][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+4]
	      -d32_p32*OLP1[2][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+1]
	      -d32_m32*OLP1[2][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+3]
              +d32_p32*OLP1[2][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+2] );

	    *sumz2i -= fugou*(
               sqrt(3.0)*d32_p12*OLP1[3][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L+4]
	      -sqrt(3.0)*d32_m12*OLP1[3][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L  ]
	      +d32_m32*OLP1[3][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+4]
	      -d32_p32*OLP1[3][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+1]
	      -d32_m32*OLP1[3][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+3]
              +d32_p32*OLP1[3][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+2] );
	  }

	  /***************
                         f
          ***************/

	  else if (L2==6){

            /* real contribution of l+1/2 to off diagonal up-down matrix */

	    *sumx2r += fugou*(
	      -sqrt(6.0)*d72_p12*OLP1[1][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L+1]
	      +sqrt(6.0)*d72_m12*OLP1[1][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L  ]
	      -sqrt(2.5)*d72_p32*OLP1[1][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+3]
	      +sqrt(2.5)*d72_m32*OLP1[1][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+1]
	      -sqrt(2.5)*d72_p32*OLP1[1][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+4]
	      +sqrt(2.5)*d72_m32*OLP1[1][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+2]
	      -sqrt(1.5)*d72_p52*OLP1[1][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+5]
	      +sqrt(1.5)*d72_m52*OLP1[1][Mc_AN][k][m][L+5]*OLP1[0][Mj_AN][kl][n][L+3]
	      -sqrt(1.5)*d72_p52*OLP1[1][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+6]
	      +sqrt(1.5)*d72_m52*OLP1[1][Mc_AN][k][m][L+6]*OLP1[0][Mj_AN][kl][n][L+4] );

	    *sumy2r += fugou*(
	      -sqrt(6.0)*d72_p12*OLP1[2][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L+1]
	      +sqrt(6.0)*d72_m12*OLP1[2][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L  ]
	      -sqrt(2.5)*d72_p32*OLP1[2][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+3]
	      +sqrt(2.5)*d72_m32*OLP1[2][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+1]
	      -sqrt(2.5)*d72_p32*OLP1[2][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+4]
	      +sqrt(2.5)*d72_m32*OLP1[2][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+2]
	      -sqrt(1.5)*d72_p52*OLP1[2][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+5]
	      +sqrt(1.5)*d72_m52*OLP1[2][Mc_AN][k][m][L+5]*OLP1[0][Mj_AN][kl][n][L+3]
	      -sqrt(1.5)*d72_p52*OLP1[2][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+6]
	      +sqrt(1.5)*d72_m52*OLP1[2][Mc_AN][k][m][L+6]*OLP1[0][Mj_AN][kl][n][L+4] );

	    *sumz2r += fugou*(
	      -sqrt(6.0)*d72_p12*OLP1[3][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L+1]
	      +sqrt(6.0)*d72_m12*OLP1[3][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L  ]
	      -sqrt(2.5)*d72_p32*OLP1[3][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+3]
	      +sqrt(2.5)*d72_m32*OLP1[3][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+1]
	      -sqrt(2.5)*d72_p32*OLP1[3][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+4]
	      +sqrt(2.5)*d72_m32*OLP1[3][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+2]
	      -sqrt(1.5)*d72_p52*OLP1[3][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+5]
	      +sqrt(1.5)*d72_m52*OLP1[3][Mc_AN][k][m][L+5]*OLP1[0][Mj_AN][kl][n][L+3]
	      -sqrt(1.5)*d72_p52*OLP1[3][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+6]
	      +sqrt(1.5)*d72_m52*OLP1[3][Mc_AN][k][m][L+6]*OLP1[0][Mj_AN][kl][n][L+4] );

            /* imaginary contribution of l+1/2 to off diagonal up-down matrix */

	    *sumx2i += fugou*(
	       sqrt(6.0)*d72_p12*OLP1[1][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L+2]
	      -sqrt(6.0)*d72_m12*OLP1[1][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L  ]
	      +sqrt(2.5)*d72_p32*OLP1[1][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+4]
	      -sqrt(2.5)*d72_m32*OLP1[1][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+1]
	      -sqrt(2.5)*d72_p32*OLP1[1][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+3]
	      +sqrt(2.5)*d72_m32*OLP1[1][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+2]
	      +sqrt(1.5)*d72_p52*OLP1[1][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+6]
	      -sqrt(1.5)*d72_m52*OLP1[1][Mc_AN][k][m][L+6]*OLP1[0][Mj_AN][kl][n][L+3]
	      -sqrt(1.5)*d72_p52*OLP1[1][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+5]
	      +sqrt(1.5)*d72_m52*OLP1[1][Mc_AN][k][m][L+5]*OLP1[0][Mj_AN][kl][n][L+4] );

	    *sumy2i += fugou*(
	       sqrt(6.0)*d72_p12*OLP1[2][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L+2]
	      -sqrt(6.0)*d72_m12*OLP1[2][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L  ]
	      +sqrt(2.5)*d72_p32*OLP1[2][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+4]
	      -sqrt(2.5)*d72_m32*OLP1[2][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+1]
	      -sqrt(2.5)*d72_p32*OLP1[2][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+3]
	      +sqrt(2.5)*d72_m32*OLP1[2][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+2]
	      +sqrt(1.5)*d72_p52*OLP1[2][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+6]
	      -sqrt(1.5)*d72_m52*OLP1[2][Mc_AN][k][m][L+6]*OLP1[0][Mj_AN][kl][n][L+3]
	      -sqrt(1.5)*d72_p52*OLP1[2][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+5]
	      +sqrt(1.5)*d72_m52*OLP1[2][Mc_AN][k][m][L+5]*OLP1[0][Mj_AN][kl][n][L+4] );

	    *sumz2i += fugou*(
	       sqrt(6.0)*d72_p12*OLP1[3][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L+2]
	      -sqrt(6.0)*d72_m12*OLP1[3][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L  ]
	      +sqrt(2.5)*d72_p32*OLP1[3][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+4]
	      -sqrt(2.5)*d72_m32*OLP1[3][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+1]
	      -sqrt(2.5)*d72_p32*OLP1[3][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+3]
	      +sqrt(2.5)*d72_m32*OLP1[3][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+2]
	      +sqrt(1.5)*d72_p52*OLP1[3][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+6]
	      -sqrt(1.5)*d72_m52*OLP1[3][Mc_AN][k][m][L+6]*OLP1[0][Mj_AN][kl][n][L+3]
	      -sqrt(1.5)*d72_p52*OLP1[3][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+5]
	      +sqrt(1.5)*d72_m52*OLP1[3][Mc_AN][k][m][L+5]*OLP1[0][Mj_AN][kl][n][L+4] );

            /* real contribution of l-1/2 for to off-diagonal up-down matrix */

            *sumx2r -= fugou*(
	      -sqrt(6.0)*d52_p12*OLP1[1][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L+1]
	      +sqrt(6.0)*d52_m12*OLP1[1][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L  ]
	      -sqrt(2.5)*d52_p32*OLP1[1][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+3]
	      +sqrt(2.5)*d52_m32*OLP1[1][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+1]
	      -sqrt(2.5)*d52_p32*OLP1[1][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+4]
	      +sqrt(2.5)*d52_m32*OLP1[1][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+2]
	      -sqrt(1.5)*d52_p52*OLP1[1][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+5]
	      +sqrt(1.5)*d52_m52*OLP1[1][Mc_AN][k][m][L+5]*OLP1[0][Mj_AN][kl][n][L+3]
	      -sqrt(1.5)*d52_p52*OLP1[1][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+6]
	      +sqrt(1.5)*d52_m52*OLP1[1][Mc_AN][k][m][L+6]*OLP1[0][Mj_AN][kl][n][L+4] );

            *sumy2r -= fugou*(
	      -sqrt(6.0)*d52_p12*OLP1[2][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L+1]
	      +sqrt(6.0)*d52_m12*OLP1[2][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L  ]
	      -sqrt(2.5)*d52_p32*OLP1[2][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+3]
	      +sqrt(2.5)*d52_m32*OLP1[2][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+1]
	      -sqrt(2.5)*d52_p32*OLP1[2][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+4]
	      +sqrt(2.5)*d52_m32*OLP1[2][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+2]
	      -sqrt(1.5)*d52_p52*OLP1[2][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+5]
	      +sqrt(1.5)*d52_m52*OLP1[2][Mc_AN][k][m][L+5]*OLP1[0][Mj_AN][kl][n][L+3]
	      -sqrt(1.5)*d52_p52*OLP1[2][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+6]
	      +sqrt(1.5)*d52_m52*OLP1[2][Mc_AN][k][m][L+6]*OLP1[0][Mj_AN][kl][n][L+4] );

            *sumz2r -= fugou*(
	      -sqrt(6.0)*d52_p12*OLP1[3][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L+1]
	      +sqrt(6.0)*d52_m12*OLP1[3][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L  ]
	      -sqrt(2.5)*d52_p32*OLP1[3][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+3]
	      +sqrt(2.5)*d52_m32*OLP1[3][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+1]
	      -sqrt(2.5)*d52_p32*OLP1[3][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+4]
	      +sqrt(2.5)*d52_m32*OLP1[3][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+2]
	      -sqrt(1.5)*d52_p52*OLP1[3][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+5]
	      +sqrt(1.5)*d52_m52*OLP1[3][Mc_AN][k][m][L+5]*OLP1[0][Mj_AN][kl][n][L+3]
	      -sqrt(1.5)*d52_p52*OLP1[3][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+6]
	      +sqrt(1.5)*d52_m52*OLP1[3][Mc_AN][k][m][L+6]*OLP1[0][Mj_AN][kl][n][L+4] );

            /* imaginary contribution of l-1/2 to off diagonal up-down matrix */

	    *sumx2i -= fugou*(
	       sqrt(6.0)*d52_p12*OLP1[1][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L+2]
	      -sqrt(6.0)*d52_m12*OLP1[1][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L  ]
	      +sqrt(2.5)*d52_p32*OLP1[1][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+4]
	      -sqrt(2.5)*d52_m32*OLP1[1][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+1]
	      -sqrt(2.5)*d52_p32*OLP1[1][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+3]
	      +sqrt(2.5)*d52_m32*OLP1[1][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+2]
	      +sqrt(1.5)*d52_p52*OLP1[1][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+6]
	      -sqrt(1.5)*d52_m52*OLP1[1][Mc_AN][k][m][L+6]*OLP1[0][Mj_AN][kl][n][L+3]
	      -sqrt(1.5)*d52_p52*OLP1[1][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+5]
	      +sqrt(1.5)*d52_m52*OLP1[1][Mc_AN][k][m][L+5]*OLP1[0][Mj_AN][kl][n][L+4] );

	    *sumy2i -= fugou*(
	       sqrt(6.0)*d52_p12*OLP1[2][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L+2]
	      -sqrt(6.0)*d52_m12*OLP1[2][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L  ]
	      +sqrt(2.5)*d52_p32*OLP1[2][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+4]
	      -sqrt(2.5)*d52_m32*OLP1[2][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+1]
	      -sqrt(2.5)*d52_p32*OLP1[2][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+3]
	      +sqrt(2.5)*d52_m32*OLP1[2][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+2]
	      +sqrt(1.5)*d52_p52*OLP1[2][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+6]
	      -sqrt(1.5)*d52_m52*OLP1[2][Mc_AN][k][m][L+6]*OLP1[0][Mj_AN][kl][n][L+3]
	      -sqrt(1.5)*d52_p52*OLP1[2][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+5]
	      +sqrt(1.5)*d52_m52*OLP1[2][Mc_AN][k][m][L+5]*OLP1[0][Mj_AN][kl][n][L+4] );

	    *sumz2i -= fugou*(
	       sqrt(6.0)*d52_p12*OLP1[3][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L+2]
	      -sqrt(6.0)*d52_m12*OLP1[3][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L  ]
	      +sqrt(2.5)*d52_p32*OLP1[3][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+4]
	      -sqrt(2.5)*d52_m32*OLP1[3][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+1]
	      -sqrt(2.5)*d52_p32*OLP1[3][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+3]
	      +sqrt(2.5)*d52_m32*OLP1[3][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+2]
	      +sqrt(1.5)*d52_p52*OLP1[3][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+6]
	      -sqrt(1.5)*d52_m52*OLP1[3][Mc_AN][k][m][L+6]*OLP1[0][Mj_AN][kl][n][L+3]
	      -sqrt(1.5)*d52_p52*OLP1[3][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+5]
	      +sqrt(1.5)*d52_m52*OLP1[3][Mc_AN][k][m][L+5]*OLP1[0][Mj_AN][kl][n][L+4] );
	  }

        } /* if (SpinP_switch==3) */

	/****************************************************
            off-diagonal contribution on up-up and dn-dn
	****************************************************/

        /* p */

	if (L2==2){

          /* contribution of l+1/2 for up spin */

	  *sumx0i += 0.5*fugou*(
	    +( d32_m12-3.0*d32_p32)*OLP1[1][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L+1]
            +(-d32_m12+3.0*d32_p32)*OLP1[1][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L  ] );

	  *sumy0i += 0.5*fugou*(
	    +( d32_m12-3.0*d32_p32)*OLP1[2][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L+1]
            +(-d32_m12+3.0*d32_p32)*OLP1[2][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L  ] );

	  *sumz0i += 0.5*fugou*(
	    +( d32_m12-3.0*d32_p32)*OLP1[3][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L+1]
            +(-d32_m12+3.0*d32_p32)*OLP1[3][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L  ] );

          /* contribution of l+1/2 for down spin */

	  *sumx1i += 0.5*fugou*(
	    +(-d32_p12+3.0*d32_m32)*OLP1[1][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L+1]
            +(+d32_p12-3.0*d32_m32)*OLP1[1][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L  ] );

	  *sumy1i += 0.5*fugou*(
	    +(-d32_p12+3.0*d32_m32)*OLP1[2][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L+1]
            +(+d32_p12-3.0*d32_m32)*OLP1[2][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L  ] );

	  *sumz1i += 0.5*fugou*(
	    +(-d32_p12+3.0*d32_m32)*OLP1[3][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L+1]
            +(+d32_p12-3.0*d32_m32)*OLP1[3][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L  ] );

	  /* contribution of l-1/2 for up spin */

	  *sumx0i += fugou*(
	     d12_m12*OLP1[1][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L+1]
	    -d12_m12*OLP1[1][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L  ] );

	  *sumy0i += fugou*(
	     d12_m12*OLP1[2][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L+1]
	    -d12_m12*OLP1[2][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L  ] );

	  *sumz0i += fugou*(
	     d12_m12*OLP1[3][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L+1]
	    -d12_m12*OLP1[3][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L  ] );

          /* contribution of l-1/2 for down spin */

	  *sumx1i += fugou*(
	    -d12_p12*OLP1[1][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L+1]
	    +d12_p12*OLP1[1][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L  ] );

	  *sumy1i += fugou*(
	    -d12_p12*OLP1[2][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L+1]
	    +d12_p12*OLP1[2][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L  ] );

	  *sumz1i += fugou*(
	    -d12_p12*OLP1[3][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L+1]
	    +d12_p12*OLP1[3][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L  ] );
	}

        /* d */

	else if (L2==4){

          /* contribution of l+1/2 for up spin */

	  *sumx0i += 0.5*fugou*(
	    +(     d52_m32-5.0*d52_p52)*OLP1[1][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+2]
	    +(    -d52_m32+5.0*d52_p52)*OLP1[1][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+1]
	    +( 2.0*d52_m12-4.0*d52_p32)*OLP1[1][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+4]
            +(-2.0*d52_m12+4.0*d52_p32)*OLP1[1][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+3] );

	  *sumy0i += 0.5*fugou*(
	    +(     d52_m32-5.0*d52_p52)*OLP1[2][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+2]
	    +(    -d52_m32+5.0*d52_p52)*OLP1[2][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+1]
	    +( 2.0*d52_m12-4.0*d52_p32)*OLP1[2][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+4]
            +(-2.0*d52_m12+4.0*d52_p32)*OLP1[2][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+3] );

	  *sumz0i += 0.5*fugou*(
	    +(     d52_m32-5.0*d52_p52)*OLP1[3][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+2]
	    +(    -d52_m32+5.0*d52_p52)*OLP1[3][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+1]
	    +( 2.0*d52_m12-4.0*d52_p32)*OLP1[3][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+4]
            +(-2.0*d52_m12+4.0*d52_p32)*OLP1[3][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+3] );

          /* contribution of l+1/2 for down spin */

	  *sumx1i += 0.5*fugou*(
	    -(     d52_p32-5.0*d52_m52)*OLP1[1][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+2]
	    -(    -d52_p32+5.0*d52_m52)*OLP1[1][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+1]
	    -( 2.0*d52_p12-4.0*d52_m32)*OLP1[1][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+4]
            -(-2.0*d52_p12+4.0*d52_m32)*OLP1[1][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+3] );

	  *sumy1i += 0.5*fugou*(
	    -(     d52_p32-5.0*d52_m52)*OLP1[2][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+2]
	    -(    -d52_p32+5.0*d52_m52)*OLP1[2][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+1]
	    -( 2.0*d52_p12-4.0*d52_m32)*OLP1[2][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+4]
            -(-2.0*d52_p12+4.0*d52_m32)*OLP1[2][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+3] );

	  *sumz1i += 0.5*fugou*(
	    -(     d52_p32-5.0*d52_m52)*OLP1[3][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+2]
	    -(    -d52_p32+5.0*d52_m52)*OLP1[3][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+1]
	    -( 2.0*d52_p12-4.0*d52_m32)*OLP1[3][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+4]
            -(-2.0*d52_p12+4.0*d52_m32)*OLP1[3][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+3] );

          /* contribution of l-1/2 for up spin */

	  *sumx0i += 0.5*fugou*(
	     (         4.0*d32_m32)*OLP1[1][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+2]
	    +(        -4.0*d32_m32)*OLP1[1][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+1]
	    +( 3.0*d32_m12-d32_p32)*OLP1[1][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+4]
            +(-3.0*d32_m12+d32_p32)*OLP1[1][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+3] );

	  *sumy0i += 0.5*fugou*(
	     (         4.0*d32_m32)*OLP1[2][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+2]
	    +(        -4.0*d32_m32)*OLP1[2][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+1]
	    +( 3.0*d32_m12-d32_p32)*OLP1[2][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+4]
            +(-3.0*d32_m12+d32_p32)*OLP1[2][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+3] );

	  *sumz0i += 0.5*fugou*(
	     (         4.0*d32_m32)*OLP1[3][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+2]
	    +(        -4.0*d32_m32)*OLP1[3][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+1]
	    +( 3.0*d32_m12-d32_p32)*OLP1[3][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+4]
            +(-3.0*d32_m12+d32_p32)*OLP1[3][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+3] );

          /* contribution of l-1/2 for down spin */

	  *sumx1i += 0.5*fugou*(
	     (        -4.0*d32_p32)*OLP1[1][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+2]
	    +(        +4.0*d32_p32)*OLP1[1][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+1]
	    -( 3.0*d32_p12-d32_m32)*OLP1[1][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+4]
            -(-3.0*d32_p12+d32_m32)*OLP1[1][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+3] );

	  *sumy1i += 0.5*fugou*(
	     (        -4.0*d32_p32)*OLP1[2][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+2]
	    +(        +4.0*d32_p32)*OLP1[2][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+1]
	    -( 3.0*d32_p12-d32_m32)*OLP1[2][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+4]
            -(-3.0*d32_p12+d32_m32)*OLP1[2][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+3] );

	  *sumz1i += 0.5*fugou*(
	     (        -4.0*d32_p32)*OLP1[3][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+2]
	    +(        +4.0*d32_p32)*OLP1[3][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+1]
	    -( 3.0*d32_p12-d32_m32)*OLP1[3][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+4]
            -(-3.0*d32_p12+d32_m32)*OLP1[3][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+3] );
	}

        /* f */

	else if (L2==6){

          /* contribution of l+1/2 for up spin */

	  *sumx0i += 0.5*fugou*(
	     ( 3.0*d72_m12-5.0*d72_p32)*OLP1[1][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+2]
	    +(-3.0*d72_m12+5.0*d72_p32)*OLP1[1][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+1]
	    +( 2.0*d72_m32-6.0*d72_p52)*OLP1[1][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+4]
	    +(-2.0*d72_m32+6.0*d72_p52)*OLP1[1][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+3]
	    +( 1.0*d72_m52-7.0*d72_p72)*OLP1[1][Mc_AN][k][m][L+5]*OLP1[0][Mj_AN][kl][n][L+6]
            +(-1.0*d72_m52+7.0*d72_p72)*OLP1[1][Mc_AN][k][m][L+6]*OLP1[0][Mj_AN][kl][n][L+5] );

	  *sumy0i += 0.5*fugou*(
	     ( 3.0*d72_m12-5.0*d72_p32)*OLP1[2][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+2]
	    +(-3.0*d72_m12+5.0*d72_p32)*OLP1[2][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+1]
	    +( 2.0*d72_m32-6.0*d72_p52)*OLP1[2][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+4]
	    +(-2.0*d72_m32+6.0*d72_p52)*OLP1[2][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+3]
	    +( 1.0*d72_m52-7.0*d72_p72)*OLP1[2][Mc_AN][k][m][L+5]*OLP1[0][Mj_AN][kl][n][L+6]
            +(-1.0*d72_m52+7.0*d72_p72)*OLP1[2][Mc_AN][k][m][L+6]*OLP1[0][Mj_AN][kl][n][L+5] );

	  *sumz0i += 0.5*fugou*(
	     ( 3.0*d72_m12-5.0*d72_p32)*OLP1[3][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+2]
	    +(-3.0*d72_m12+5.0*d72_p32)*OLP1[3][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+1]
	    +( 2.0*d72_m32-6.0*d72_p52)*OLP1[3][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+4]
	    +(-2.0*d72_m32+6.0*d72_p52)*OLP1[3][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+3]
	    +( 1.0*d72_m52-7.0*d72_p72)*OLP1[3][Mc_AN][k][m][L+5]*OLP1[0][Mj_AN][kl][n][L+6]
            +(-1.0*d72_m52+7.0*d72_p72)*OLP1[3][Mc_AN][k][m][L+6]*OLP1[0][Mj_AN][kl][n][L+5] );

          /* contribution of l+1/2 for down spin */

	  *sumx1i += 0.5*fugou*(
	    -( 3.0*d72_p12-5.0*d72_m32)*OLP1[1][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+2]
	    -(-3.0*d72_p12+5.0*d72_m32)*OLP1[1][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+1]
	    -( 2.0*d72_p32-6.0*d72_m52)*OLP1[1][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+4]
	    -(-2.0*d72_p32+6.0*d72_m52)*OLP1[1][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+3]
	    -( 1.0*d72_p52-7.0*d72_m72)*OLP1[1][Mc_AN][k][m][L+5]*OLP1[0][Mj_AN][kl][n][L+6]
	    -(-1.0*d72_p52+7.0*d72_m72)*OLP1[1][Mc_AN][k][m][L+6]*OLP1[0][Mj_AN][kl][n][L+5] );

	  *sumy1i += 0.5*fugou*(
	    -( 3.0*d72_p12-5.0*d72_m32)*OLP1[2][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+2]
	    -(-3.0*d72_p12+5.0*d72_m32)*OLP1[2][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+1]
	    -( 2.0*d72_p32-6.0*d72_m52)*OLP1[2][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+4]
	    -(-2.0*d72_p32+6.0*d72_m52)*OLP1[2][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+3]
	    -( 1.0*d72_p52-7.0*d72_m72)*OLP1[2][Mc_AN][k][m][L+5]*OLP1[0][Mj_AN][kl][n][L+6]
	    -(-1.0*d72_p52+7.0*d72_m72)*OLP1[2][Mc_AN][k][m][L+6]*OLP1[0][Mj_AN][kl][n][L+5] );

	  *sumz1i += 0.5*fugou*(
	    -( 3.0*d72_p12-5.0*d72_m32)*OLP1[3][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+2]
	    -(-3.0*d72_p12+5.0*d72_m32)*OLP1[3][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+1]
	    -( 2.0*d72_p32-6.0*d72_m52)*OLP1[3][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+4]
	    -(-2.0*d72_p32+6.0*d72_m52)*OLP1[3][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+3]
	    -( 1.0*d72_p52-7.0*d72_m72)*OLP1[3][Mc_AN][k][m][L+5]*OLP1[0][Mj_AN][kl][n][L+6]
	    -(-1.0*d72_p52+7.0*d72_m72)*OLP1[3][Mc_AN][k][m][L+6]*OLP1[0][Mj_AN][kl][n][L+5] );

          /* contribution of l-1/2 for up spin */

	  *sumx0i += 0.5*fugou*(
	     ( 4.0*d52_m12-2.0*d52_p32)*OLP1[1][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+2]
	    +(-4.0*d52_m12+2.0*d52_p32)*OLP1[1][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+1]
	    +( 5.0*d52_m32-1.0*d52_p52)*OLP1[1][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+4]
	    +(-5.0*d52_m32+1.0*d52_p52)*OLP1[1][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+3]
	    +(+6.0*d52_m52            )*OLP1[1][Mc_AN][k][m][L+5]*OLP1[0][Mj_AN][kl][n][L+6]
	    +(-6.0*d52_m52            )*OLP1[1][Mc_AN][k][m][L+6]*OLP1[0][Mj_AN][kl][n][L+5] );

	  *sumy0i += 0.5*fugou*(
	     ( 4.0*d52_m12-2.0*d52_p32)*OLP1[2][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+2]
	    +(-4.0*d52_m12+2.0*d52_p32)*OLP1[2][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+1]
	    +( 5.0*d52_m32-1.0*d52_p52)*OLP1[2][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+4]
	    +(-5.0*d52_m32+1.0*d52_p52)*OLP1[2][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+3]
	    +(+6.0*d52_m52            )*OLP1[2][Mc_AN][k][m][L+5]*OLP1[0][Mj_AN][kl][n][L+6]
	    +(-6.0*d52_m52            )*OLP1[2][Mc_AN][k][m][L+6]*OLP1[0][Mj_AN][kl][n][L+5] );

	  *sumz0i += 0.5*fugou*(
	     ( 4.0*d52_m12-2.0*d52_p32)*OLP1[3][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+2]
	    +(-4.0*d52_m12+2.0*d52_p32)*OLP1[3][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+1]
	    +( 5.0*d52_m32-1.0*d52_p52)*OLP1[3][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+4]
	    +(-5.0*d52_m32+1.0*d52_p52)*OLP1[3][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+3]
	    +(+6.0*d52_m52            )*OLP1[3][Mc_AN][k][m][L+5]*OLP1[0][Mj_AN][kl][n][L+6]
	    +(-6.0*d52_m52            )*OLP1[3][Mc_AN][k][m][L+6]*OLP1[0][Mj_AN][kl][n][L+5] );

          /* contribution of l-1/2 for down spin */

	  *sumx1i += 0.5*fugou*(
	    -( 4.0*d52_p12-2.0*d52_m32)*OLP1[1][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+2]
	    -(-4.0*d52_p12+2.0*d52_m32)*OLP1[1][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+1]
	    -( 5.0*d52_p32-1.0*d52_m52)*OLP1[1][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+4]
	    -(-5.0*d52_p32+1.0*d52_m52)*OLP1[1][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+3]
	    -(+6.0*d52_p52            )*OLP1[1][Mc_AN][k][m][L+5]*OLP1[0][Mj_AN][kl][n][L+6]
	    -(-6.0*d52_p52            )*OLP1[1][Mc_AN][k][m][L+6]*OLP1[0][Mj_AN][kl][n][L+5] );

	  *sumy1i += 0.5*fugou*(
	    -( 4.0*d52_p12-2.0*d52_m32)*OLP1[2][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+2]
	    -(-4.0*d52_p12+2.0*d52_m32)*OLP1[2][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+1]
	    -( 5.0*d52_p32-1.0*d52_m52)*OLP1[2][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+4]
	    -(-5.0*d52_p32+1.0*d52_m52)*OLP1[2][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+3]
	    -(+6.0*d52_p52            )*OLP1[2][Mc_AN][k][m][L+5]*OLP1[0][Mj_AN][kl][n][L+6]
	    -(-6.0*d52_p52            )*OLP1[2][Mc_AN][k][m][L+6]*OLP1[0][Mj_AN][kl][n][L+5] );

	  *sumz1i += 0.5*fugou*(
	    -( 4.0*d52_p12-2.0*d52_m32)*OLP1[3][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+2]
	    -(-4.0*d52_p12+2.0*d52_m32)*OLP1[3][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+1]
	    -( 5.0*d52_p32-1.0*d52_m52)*OLP1[3][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+4]
	    -(-5.0*d52_p32+1.0*d52_m52)*OLP1[3][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+3]
	    -(+6.0*d52_p52            )*OLP1[3][Mc_AN][k][m][L+5]*OLP1[0][Mj_AN][kl][n][L+6]
	    -(-6.0*d52_p52            )*OLP1[3][Mc_AN][k][m][L+6]*OLP1[0][Mj_AN][kl][n][L+5] );
	}

	/****************************************************
             diagonal contribution on up-up and dn-dn
	****************************************************/

	/* s */

	if (L2==0){

	  /* VNL for j=l+1/2 */

	  *sumx0r += d12_p12*OLP1[1][Mc_AN][k][m][L]*OLP1[0][Mj_AN][kl][n][L];
	  *sumy0r += d12_p12*OLP1[2][Mc_AN][k][m][L]*OLP1[0][Mj_AN][kl][n][L];
	  *sumz0r += d12_p12*OLP1[3][Mc_AN][k][m][L]*OLP1[0][Mj_AN][kl][n][L];

	  *sumx1r += d12_m12*OLP1[1][Mc_AN][k][m][L]*OLP1[0][Mj_AN][kl][n][L];
	  *sumy1r += d12_m12*OLP1[2][Mc_AN][k][m][L]*OLP1[0][Mj_AN][kl][n][L];
	  *sumz1r += d12_m12*OLP1[3][Mc_AN][k][m][L]*OLP1[0][Mj_AN][kl][n][L];

	  /* note that VNL for j=l-1/2 is zero */
	}

	/* p */

	else if (L2==2){

	  /* VNL for j=l+1/2 */
	  *sumx0r += 0.5*(d32_m12+3.0*d32_p32)*OLP1[1][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L  ];
	  *sumx0r += 0.5*(d32_m12+3.0*d32_p32)*OLP1[1][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+1];
	  *sumx0r += 0.5*(        4.0*d32_p12)*OLP1[1][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+2];

	  *sumy0r += 0.5*(d32_m12+3.0*d32_p32)*OLP1[2][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L  ];
	  *sumy0r += 0.5*(d32_m12+3.0*d32_p32)*OLP1[2][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+1];
	  *sumy0r += 0.5*(        4.0*d32_p12)*OLP1[2][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+2];

	  *sumz0r += 0.5*(d32_m12+3.0*d32_p32)*OLP1[3][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L  ];
	  *sumz0r += 0.5*(d32_m12+3.0*d32_p32)*OLP1[3][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+1];
	  *sumz0r += 0.5*(        4.0*d32_p12)*OLP1[3][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+2];

	  *sumx1r += 0.5*(d32_p12+3.0*d32_m32)*OLP1[1][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L  ];
	  *sumx1r += 0.5*(d32_p12+3.0*d32_m32)*OLP1[1][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+1];
	  *sumx1r += 0.5*(        4.0*d32_m12)*OLP1[1][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+2];

	  *sumy1r += 0.5*(d32_p12+3.0*d32_m32)*OLP1[2][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L  ];
	  *sumy1r += 0.5*(d32_p12+3.0*d32_m32)*OLP1[2][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+1];
	  *sumy1r += 0.5*(        4.0*d32_m12)*OLP1[2][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+2];

	  *sumz1r += 0.5*(d32_p12+3.0*d32_m32)*OLP1[3][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L  ];
	  *sumz1r += 0.5*(d32_p12+3.0*d32_m32)*OLP1[3][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+1];
	  *sumz1r += 0.5*(        4.0*d32_m12)*OLP1[3][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+2];

	  /* VNL for j=l-1/2 */
	  *sumx0r += d12_m12*OLP1[1][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L  ];
	  *sumx0r += d12_m12*OLP1[1][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+1];
	  *sumx0r += d12_p12*OLP1[1][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+2];

	  *sumy0r += d12_m12*OLP1[2][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L  ];
	  *sumy0r += d12_m12*OLP1[2][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+1];
	  *sumy0r += d12_p12*OLP1[2][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+2];

	  *sumz0r += d12_m12*OLP1[3][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L  ];
	  *sumz0r += d12_m12*OLP1[3][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+1];
	  *sumz0r += d12_p12*OLP1[3][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+2];

	  *sumx1r += d12_p12*OLP1[1][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L  ];
	  *sumx1r += d12_p12*OLP1[1][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+1];
	  *sumx1r += d12_m12*OLP1[1][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+2];

	  *sumy1r += d12_p12*OLP1[2][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L  ];
	  *sumy1r += d12_p12*OLP1[2][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+1];
	  *sumy1r += d12_m12*OLP1[2][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+2];

	  *sumz1r += d12_p12*OLP1[3][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L  ];
	  *sumz1r += d12_p12*OLP1[3][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+1];
	  *sumz1r += d12_m12*OLP1[3][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+2];
	}

	/* d */

	else if (L2==4){

	  /* VNL for j=l+1/2 */
	  *sumx0r += 0.5*(            6.0*d52_p12)*OLP1[1][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L  ];
	  *sumx0r += 0.5*(1.0*d52_m32+5.0*d52_p52)*OLP1[1][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+1];
	  *sumx0r += 0.5*(1.0*d52_m32+5.0*d52_p52)*OLP1[1][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+2];
	  *sumx0r += 0.5*(2.0*d52_m12+4.0*d52_p32)*OLP1[1][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+3];
	  *sumx0r += 0.5*(2.0*d52_m12+4.0*d52_p32)*OLP1[1][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+4];

	  *sumy0r += 0.5*(            6.0*d52_p12)*OLP1[2][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L  ];
	  *sumy0r += 0.5*(1.0*d52_m32+5.0*d52_p52)*OLP1[2][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+1];
	  *sumy0r += 0.5*(1.0*d52_m32+5.0*d52_p52)*OLP1[2][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+2];
	  *sumy0r += 0.5*(2.0*d52_m12+4.0*d52_p32)*OLP1[2][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+3];
	  *sumy0r += 0.5*(2.0*d52_m12+4.0*d52_p32)*OLP1[2][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+4];

	  *sumz0r += 0.5*(            6.0*d52_p12)*OLP1[3][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L  ];
	  *sumz0r += 0.5*(1.0*d52_m32+5.0*d52_p52)*OLP1[3][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+1];
	  *sumz0r += 0.5*(1.0*d52_m32+5.0*d52_p52)*OLP1[3][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+2];
	  *sumz0r += 0.5*(2.0*d52_m12+4.0*d52_p32)*OLP1[3][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+3];
	  *sumz0r += 0.5*(2.0*d52_m12+4.0*d52_p32)*OLP1[3][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+4];

	  *sumx1r += 0.5*(            6.0*d52_m12)*OLP1[1][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L  ];
	  *sumx1r += 0.5*(1.0*d52_p32+5.0*d52_m52)*OLP1[1][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+1];
	  *sumx1r += 0.5*(1.0*d52_p32+5.0*d52_m52)*OLP1[1][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+2];
	  *sumx1r += 0.5*(2.0*d52_p12+4.0*d52_m32)*OLP1[1][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+3];
	  *sumx1r += 0.5*(2.0*d52_p12+4.0*d52_m32)*OLP1[1][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+4];

	  *sumy1r += 0.5*(            6.0*d52_m12)*OLP1[2][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L  ];
	  *sumy1r += 0.5*(1.0*d52_p32+5.0*d52_m52)*OLP1[2][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+1];
	  *sumy1r += 0.5*(1.0*d52_p32+5.0*d52_m52)*OLP1[2][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+2];
	  *sumy1r += 0.5*(2.0*d52_p12+4.0*d52_m32)*OLP1[2][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+3];
	  *sumy1r += 0.5*(2.0*d52_p12+4.0*d52_m32)*OLP1[2][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+4];

	  *sumz1r += 0.5*(            6.0*d52_m12)*OLP1[3][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L  ];
	  *sumz1r += 0.5*(1.0*d52_p32+5.0*d52_m52)*OLP1[3][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+1];
	  *sumz1r += 0.5*(1.0*d52_p32+5.0*d52_m52)*OLP1[3][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+2];
	  *sumz1r += 0.5*(2.0*d52_p12+4.0*d52_m32)*OLP1[3][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+3];
	  *sumz1r += 0.5*(2.0*d52_p12+4.0*d52_m32)*OLP1[3][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+4];

	  /* VNL for j=l-1/2 */
	  *sumx0r += 0.5*(            4.0*d32_p12)*OLP1[1][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L  ];
	  *sumx0r += 0.5*(            4.0*d32_m32)*OLP1[1][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+1];
	  *sumx0r += 0.5*(            4.0*d32_m32)*OLP1[1][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+2];
	  *sumx0r += 0.5*(3.0*d32_m12+1.0*d32_p32)*OLP1[1][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+3];
	  *sumx0r += 0.5*(3.0*d32_m12+1.0*d32_p32)*OLP1[1][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+4];

	  *sumy0r += 0.5*(            4.0*d32_p12)*OLP1[2][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L  ];
	  *sumy0r += 0.5*(            4.0*d32_m32)*OLP1[2][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+1];
	  *sumy0r += 0.5*(            4.0*d32_m32)*OLP1[2][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+2];
	  *sumy0r += 0.5*(3.0*d32_m12+1.0*d32_p32)*OLP1[2][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+3];
	  *sumy0r += 0.5*(3.0*d32_m12+1.0*d32_p32)*OLP1[2][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+4];

	  *sumz0r += 0.5*(            4.0*d32_p12)*OLP1[3][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L  ];
	  *sumz0r += 0.5*(            4.0*d32_m32)*OLP1[3][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+1];
	  *sumz0r += 0.5*(            4.0*d32_m32)*OLP1[3][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+2];
	  *sumz0r += 0.5*(3.0*d32_m12+1.0*d32_p32)*OLP1[3][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+3];
	  *sumz0r += 0.5*(3.0*d32_m12+1.0*d32_p32)*OLP1[3][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+4];

	  *sumx1r += 0.5*(            4.0*d32_m12)*OLP1[1][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L  ];
	  *sumx1r += 0.5*(            4.0*d32_p32)*OLP1[1][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+1];
	  *sumx1r += 0.5*(            4.0*d32_p32)*OLP1[1][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+2];
	  *sumx1r += 0.5*(3.0*d32_p12+1.0*d32_m32)*OLP1[1][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+3];
	  *sumx1r += 0.5*(3.0*d32_p12+1.0*d32_m32)*OLP1[1][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+4];

	  *sumy1r += 0.5*(            4.0*d32_m12)*OLP1[2][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L  ];
	  *sumy1r += 0.5*(            4.0*d32_p32)*OLP1[2][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+1];
	  *sumy1r += 0.5*(            4.0*d32_p32)*OLP1[2][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+2];
	  *sumy1r += 0.5*(3.0*d32_p12+1.0*d32_m32)*OLP1[2][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+3];
	  *sumy1r += 0.5*(3.0*d32_p12+1.0*d32_m32)*OLP1[2][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+4];

	  *sumz1r += 0.5*(            4.0*d32_m12)*OLP1[3][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L  ];
	  *sumz1r += 0.5*(            4.0*d32_p32)*OLP1[3][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+1];
	  *sumz1r += 0.5*(            4.0*d32_p32)*OLP1[3][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+2];
	  *sumz1r += 0.5*(3.0*d32_p12+1.0*d32_m32)*OLP1[3][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+3];
	  *sumz1r += 0.5*(3.0*d32_p12+1.0*d32_m32)*OLP1[3][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+4];
	}

	/* f */

	else if (L2==6){

	  /* VNL for j=l+1/2 */
	  *sumx0r += 0.5*(            8.0*d72_p12)*OLP1[1][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L  ];
	  *sumx0r += 0.5*(3.0*d72_m12+5.0*d72_p32)*OLP1[1][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+1];
	  *sumx0r += 0.5*(3.0*d72_m12+5.0*d72_p32)*OLP1[1][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+2];
	  *sumx0r += 0.5*(2.0*d72_m32+6.0*d72_p52)*OLP1[1][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+3];
	  *sumx0r += 0.5*(2.0*d72_m32+6.0*d72_p52)*OLP1[1][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+4];
	  *sumx0r += 0.5*(1.0*d72_m52+7.0*d72_p72)*OLP1[1][Mc_AN][k][m][L+5]*OLP1[0][Mj_AN][kl][n][L+5];
	  *sumx0r += 0.5*(1.0*d72_m52+7.0*d72_p72)*OLP1[1][Mc_AN][k][m][L+6]*OLP1[0][Mj_AN][kl][n][L+6];

	  *sumy0r += 0.5*(            8.0*d72_p12)*OLP1[2][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L  ];
	  *sumy0r += 0.5*(3.0*d72_m12+5.0*d72_p32)*OLP1[2][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+1];
	  *sumy0r += 0.5*(3.0*d72_m12+5.0*d72_p32)*OLP1[2][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+2];
	  *sumy0r += 0.5*(2.0*d72_m32+6.0*d72_p52)*OLP1[2][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+3];
	  *sumy0r += 0.5*(2.0*d72_m32+6.0*d72_p52)*OLP1[2][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+4];
	  *sumy0r += 0.5*(1.0*d72_m52+7.0*d72_p72)*OLP1[2][Mc_AN][k][m][L+5]*OLP1[0][Mj_AN][kl][n][L+5];
	  *sumy0r += 0.5*(1.0*d72_m52+7.0*d72_p72)*OLP1[2][Mc_AN][k][m][L+6]*OLP1[0][Mj_AN][kl][n][L+6];

	  *sumz0r += 0.5*(            8.0*d72_p12)*OLP1[3][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L  ];
	  *sumz0r += 0.5*(3.0*d72_m12+5.0*d72_p32)*OLP1[3][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+1];
	  *sumz0r += 0.5*(3.0*d72_m12+5.0*d72_p32)*OLP1[3][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+2];
	  *sumz0r += 0.5*(2.0*d72_m32+6.0*d72_p52)*OLP1[3][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+3];
	  *sumz0r += 0.5*(2.0*d72_m32+6.0*d72_p52)*OLP1[3][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+4];
	  *sumz0r += 0.5*(1.0*d72_m52+7.0*d72_p72)*OLP1[3][Mc_AN][k][m][L+5]*OLP1[0][Mj_AN][kl][n][L+5];
	  *sumz0r += 0.5*(1.0*d72_m52+7.0*d72_p72)*OLP1[3][Mc_AN][k][m][L+6]*OLP1[0][Mj_AN][kl][n][L+6];

	  *sumx1r += 0.5*(            8.0*d72_m12)*OLP1[1][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L  ];
	  *sumx1r += 0.5*(3.0*d72_p12+5.0*d72_m32)*OLP1[1][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+1];
	  *sumx1r += 0.5*(3.0*d72_p12+5.0*d72_m32)*OLP1[1][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+2];
	  *sumx1r += 0.5*(2.0*d72_p32+6.0*d72_m52)*OLP1[1][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+3];
	  *sumx1r += 0.5*(2.0*d72_p32+6.0*d72_m52)*OLP1[1][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+4];
	  *sumx1r += 0.5*(1.0*d72_p52+7.0*d72_m72)*OLP1[1][Mc_AN][k][m][L+5]*OLP1[0][Mj_AN][kl][n][L+5];
	  *sumx1r += 0.5*(1.0*d72_p52+7.0*d72_m72)*OLP1[1][Mc_AN][k][m][L+6]*OLP1[0][Mj_AN][kl][n][L+6];

	  *sumy1r += 0.5*(            8.0*d72_m12)*OLP1[2][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L  ];
	  *sumy1r += 0.5*(3.0*d72_p12+5.0*d72_m32)*OLP1[2][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+1];
	  *sumy1r += 0.5*(3.0*d72_p12+5.0*d72_m32)*OLP1[2][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+2];
	  *sumy1r += 0.5*(2.0*d72_p32+6.0*d72_m52)*OLP1[2][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+3];
	  *sumy1r += 0.5*(2.0*d72_p32+6.0*d72_m52)*OLP1[2][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+4];
	  *sumy1r += 0.5*(1.0*d72_p52+7.0*d72_m72)*OLP1[2][Mc_AN][k][m][L+5]*OLP1[0][Mj_AN][kl][n][L+5];
	  *sumy1r += 0.5*(1.0*d72_p52+7.0*d72_m72)*OLP1[2][Mc_AN][k][m][L+6]*OLP1[0][Mj_AN][kl][n][L+6];

	  *sumz1r += 0.5*(            8.0*d72_m12)*OLP1[3][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L  ];
	  *sumz1r += 0.5*(3.0*d72_p12+5.0*d72_m32)*OLP1[3][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+1];
	  *sumz1r += 0.5*(3.0*d72_p12+5.0*d72_m32)*OLP1[3][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+2];
	  *sumz1r += 0.5*(2.0*d72_p32+6.0*d72_m52)*OLP1[3][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+3];
	  *sumz1r += 0.5*(2.0*d72_p32+6.0*d72_m52)*OLP1[3][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+4];
	  *sumz1r += 0.5*(1.0*d72_p52+7.0*d72_m72)*OLP1[3][Mc_AN][k][m][L+5]*OLP1[0][Mj_AN][kl][n][L+5];
	  *sumz1r += 0.5*(1.0*d72_p52+7.0*d72_m72)*OLP1[3][Mc_AN][k][m][L+6]*OLP1[0][Mj_AN][kl][n][L+6];

	  /* VNL for j=l-1/2 */
	  *sumx0r += 0.5*(            6.0*d52_p12)*OLP1[1][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L  ];
	  *sumx0r += 0.5*(4.0*d52_m12+2.0*d52_p32)*OLP1[1][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+1];
	  *sumx0r += 0.5*(4.0*d52_m12+2.0*d52_p32)*OLP1[1][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+2];
	  *sumx0r += 0.5*(5.0*d52_m32+1.0*d52_p52)*OLP1[1][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+3];
	  *sumx0r += 0.5*(5.0*d52_m32+1.0*d52_p52)*OLP1[1][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+4];
	  *sumx0r += 0.5*(6.0*d52_m52            )*OLP1[1][Mc_AN][k][m][L+5]*OLP1[0][Mj_AN][kl][n][L+5];
	  *sumx0r += 0.5*(6.0*d52_m52            )*OLP1[1][Mc_AN][k][m][L+6]*OLP1[0][Mj_AN][kl][n][L+6];

	  *sumy0r += 0.5*(            6.0*d52_p12)*OLP1[2][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L  ];
	  *sumy0r += 0.5*(4.0*d52_m12+2.0*d52_p32)*OLP1[2][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+1];
	  *sumy0r += 0.5*(4.0*d52_m12+2.0*d52_p32)*OLP1[2][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+2];
	  *sumy0r += 0.5*(5.0*d52_m32+1.0*d52_p52)*OLP1[2][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+3];
	  *sumy0r += 0.5*(5.0*d52_m32+1.0*d52_p52)*OLP1[2][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+4];
	  *sumy0r += 0.5*(6.0*d52_m52            )*OLP1[2][Mc_AN][k][m][L+5]*OLP1[0][Mj_AN][kl][n][L+5];
	  *sumy0r += 0.5*(6.0*d52_m52            )*OLP1[2][Mc_AN][k][m][L+6]*OLP1[0][Mj_AN][kl][n][L+6];

	  *sumz0r += 0.5*(            6.0*d52_p12)*OLP1[3][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L  ];
	  *sumz0r += 0.5*(4.0*d52_m12+2.0*d52_p32)*OLP1[3][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+1];
	  *sumz0r += 0.5*(4.0*d52_m12+2.0*d52_p32)*OLP1[3][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+2];
	  *sumz0r += 0.5*(5.0*d52_m32+1.0*d52_p52)*OLP1[3][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+3];
	  *sumz0r += 0.5*(5.0*d52_m32+1.0*d52_p52)*OLP1[3][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+4];
	  *sumz0r += 0.5*(6.0*d52_m52            )*OLP1[3][Mc_AN][k][m][L+5]*OLP1[0][Mj_AN][kl][n][L+5];
	  *sumz0r += 0.5*(6.0*d52_m52            )*OLP1[3][Mc_AN][k][m][L+6]*OLP1[0][Mj_AN][kl][n][L+6];

	  *sumx1r += 0.5*(            6.0*d52_m12)*OLP1[1][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L  ];
	  *sumx1r += 0.5*(4.0*d52_p12+2.0*d52_m32)*OLP1[1][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+1];
	  *sumx1r += 0.5*(4.0*d52_p12+2.0*d52_m32)*OLP1[1][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+2];
	  *sumx1r += 0.5*(5.0*d52_p32+1.0*d52_m52)*OLP1[1][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+3];
	  *sumx1r += 0.5*(5.0*d52_p32+1.0*d52_m52)*OLP1[1][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+4];
	  *sumx1r += 0.5*(6.0*d52_p52            )*OLP1[1][Mc_AN][k][m][L+5]*OLP1[0][Mj_AN][kl][n][L+5];
	  *sumx1r += 0.5*(6.0*d52_p52            )*OLP1[1][Mc_AN][k][m][L+6]*OLP1[0][Mj_AN][kl][n][L+6];

	  *sumy1r += 0.5*(            6.0*d52_m12)*OLP1[2][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L  ];
	  *sumy1r += 0.5*(4.0*d52_p12+2.0*d52_m32)*OLP1[2][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+1];
	  *sumy1r += 0.5*(4.0*d52_p12+2.0*d52_m32)*OLP1[2][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+2];
	  *sumy1r += 0.5*(5.0*d52_p32+1.0*d52_m52)*OLP1[2][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+3];
	  *sumy1r += 0.5*(5.0*d52_p32+1.0*d52_m52)*OLP1[2][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+4];
	  *sumy1r += 0.5*(6.0*d52_p52            )*OLP1[2][Mc_AN][k][m][L+5]*OLP1[0][Mj_AN][kl][n][L+5];
	  *sumy1r += 0.5*(6.0*d52_p52            )*OLP1[2][Mc_AN][k][m][L+6]*OLP1[0][Mj_AN][kl][n][L+6];

	  *sumz1r += 0.5*(            6.0*d52_m12)*OLP1[3][Mc_AN][k][m][L  ]*OLP1[0][Mj_AN][kl][n][L  ];
	  *sumz1r += 0.5*(4.0*d52_p12+2.0*d52_m32)*OLP1[3][Mc_AN][k][m][L+1]*OLP1[0][Mj_AN][kl][n][L+1];
	  *sumz1r += 0.5*(4.0*d52_p12+2.0*d52_m32)*OLP1[3][Mc_AN][k][m][L+2]*OLP1[0][Mj_AN][kl][n][L+2];
	  *sumz1r += 0.5*(5.0*d52_p32+1.0*d52_m52)*OLP1[3][Mc_AN][k][m][L+3]*OLP1[0][Mj_AN][kl][n][L+3];
	  *sumz1r += 0.5*(5.0*d52_p32+1.0*d52_m52)*OLP1[3][Mc_AN][k][m][L+4]*OLP1[0][Mj_AN][kl][n][L+4];
	  *sumz1r += 0.5*(6.0*d52_p52            )*OLP1[3][Mc_AN][k][m][L+5]*OLP1[0][Mj_AN][kl][n][L+5];
	  *sumz1r += 0.5*(6.0*d52_p52            )*OLP1[3][Mc_AN][k][m][L+6]*OLP1[0][Mj_AN][kl][n][L+6];
	}

      } /* if (apply_flag==1) */

      /* increment of L */

      L += 2*l + 1;

    } /* mul */
  } /* l */

}
