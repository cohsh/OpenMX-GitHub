/**********************************************************************
  TRAN_Set_Electrode_Grid.c:

  TRAN_Set_Electrode_Grid.c is a subroutine to calculate charge density 
  near the boundary region of the extended system,  contributed from 
  the electrodes.

  The contribution is added to the regions [0:TRAN_grid_bound[0]] and 
  [TRAN_grid_bound[1]:Ngrid1-1].

  Log of TRAN_Set_Electrode_Grid.c:

     24/July/2008  Released by T. Ozaki

***********************************************************************/
/* revised by Y. Xiao for Noncollinear NEGF calculations */

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "openmx_common.h"
#include "mpi.h"
#include "basis_functions.h"
#include "fft_lines.h"
#include "radial_interpolation.h"
#include "tran_variables.h"
#include "tran_prototypes.h" 

#define print_stdout 0

static void transform_electrodes(double *const field[2], int n2, int n3);

static double Interpolated_Func(double R, double *xg, double *v, int N);
double Dot_Product(double a[4], double b[4]);



/* Evaluate the orbitals of an electrode atom at a grid point for a periodic
   image of the electrode cell. Return 0 for a point beyond their cutoff. */
static int electrode_orbitals(int side, int atom, const int cell[3], const double xyz[4],
                              double delta[3], double *chi)
{
  const int species = WhatSpecies[atom];
  double square = 0.0;
  for (int k=0; k<3; k++){
    double center = Gxyz[atom][k+1];
    for (int v=0; v<3; v++) center += cell[v]*tv_e[side][v+1][k+1];
    delta[k] = xyz[k+1]-center;
    square += delta[k]*delta[k];
  }
  if (sqrt(square)>Spe_Atom_Cut1[species]) return 0;
  basis_values(species, NULL, delta, chi);
  return 1;
}


/*
 *   input
 *             dDen_Grid_e
 *             dVHart_Grid_e
 *   
 *   output 
 *             double **ElectrodeDensity_Grid
 *             double **VHart_Boundary
 */


/*
 *  This is also used for Vtot_Grid 
 */


/* implicit input from trans_variables.h 
 *      double  **dDen_Grid_e
 *      double  **dVHart_Grid_e
 */

void TRAN_Set_Electrode_Grid(int *TRAN_Poisson_flag2)
{
  int l1[2];
  int i,j,k2,k3;
  int GNc,LB_AN_e;
  int GA_AN_e;
  int side,direction;
  int spin,p2,p3;
  int n1,n2,n3;
  int gidx;
  double xx;
  double xyz[4];
  double *Chi1,*Chi2;
  int myid;
   
  MPI_Comm_rank(MPI_COMM_WORLD, &myid);

  /* for passing TRAN_Poisson_flag to "DFT" */
  *TRAN_Poisson_flag2 = TRAN_Poisson_flag;
 
  if (myid==Host_ID){
    printf("<TRAN_Set_Electrode_Grid>\n");
  }

  /* allocation of array */

  Chi1 = (double*)malloc(sizeof(double)*List_YOUSO[7]);
  Chi2 = (double*)malloc(sizeof(double)*List_YOUSO[7]);


  /* allocation of arrays */

  if (print_stdout){
    printf("%d %d %d %d %d\n",Ngrid1,Ngrid2,Ngrid3,TRAN_grid_bound[0], TRAN_grid_bound[1]);
  }

  ElectrodeDensity_Grid = (double***)malloc(sizeof(double**)*2);
  for (side=0; side<2; side++) {
    ElectrodeDensity_Grid[side] = (double**)malloc(sizeof(double*)*(SpinP_switch_e[side]+1));
    if (side==0){ l1[0]=0; l1[1]=TRAN_grid_bound[0]; } else { l1[0]=TRAN_grid_bound[1]; l1[1]=Ngrid1-1; }
    for (spin=0; spin<=SpinP_switch_e[side]; spin++) {
      ElectrodeDensity_Grid[side][spin] = (double*)malloc(sizeof(double)*Ngrid3*Ngrid2*(l1[1]-l1[0]+1));
    }
  }

  ElectrodeADensity_Grid = (double**)malloc(sizeof(double)*2);
  for (side=0; side<2; side++) {
    if (side==0){ l1[0]=0; l1[1]=TRAN_grid_bound[0]; } else { l1[0]=TRAN_grid_bound[1]; l1[1]=Ngrid1-1; }
    ElectrodeADensity_Grid[side] = (double*)malloc(sizeof(double)*Ngrid3*Ngrid2*(l1[1]-l1[0]+1));
  }

  ElectrodedVHart_Grid = (double**)malloc(sizeof(double)*2);
  for (side=0; side<2; side++) {
    if (side==0){ l1[0]=0; l1[1]=TRAN_grid_bound[0]; } else { l1[0]=TRAN_grid_bound[1]; l1[1]=Ngrid1-1; }
    ElectrodedVHart_Grid[side] = (double*)malloc(sizeof(double)*Ngrid3*Ngrid2*(l1[1]-l1[0]+1));
  }

  side = 0;  
  //printf("ABC-1 myid=%2d side=%2d Ngrid1_e=%2d Ngrid2=%2d Ngrid3=%2d\n",myid,side,Ngrid1_e[side],Ngrid2,Ngrid3);
    
  VHart_Boundary = (dcomplex****)malloc(sizeof(dcomplex***)*2);
  for (side=0; side<2; side++) {

    //printf("ABC0 myid=%2d side=%2d Ngrid1_e=%2d Ngrid2=%2d Ngrid3=%2d\n",myid,side,Ngrid1_e[side],Ngrid2,Ngrid3);

    VHart_Boundary[side] = (dcomplex***)malloc(sizeof(dcomplex**)*Ngrid1_e[side]);
    for (n1=0; n1<Ngrid1_e[side]; n1++){
      VHart_Boundary[side][n1] = (dcomplex**)malloc(sizeof(dcomplex*)*Ngrid2);
      for (n2=0; n2<Ngrid2; n2++){
        VHart_Boundary[side][n1][n2] = (dcomplex*)malloc(sizeof(dcomplex)*Ngrid3);
      }
    }
  }



  /*
  for (side=0; side<2; side++) {
    ElectrodeDensity_Grid[side] = (double**)malloc(sizeof(double*)*(SpinP_switch_e[side]+1));
  }
  */

  /* left lead */

  //side  = 0;
  //l1[0] = 0;
  //l1[1] = TRAN_grid_bound[0];

  /*
  for (spin=0; spin<=SpinP_switch_e[side]; spin++) {
    ElectrodeDensity_Grid[side][spin] = (double*)malloc(sizeof(double)*Ngrid3*Ngrid2*(l1[1]-l1[0]+1));
  }
  */

  //ElectrodeADensity_Grid[side] = (double*)malloc(sizeof(double)*Ngrid3*Ngrid2*(l1[1]-l1[0]+1));
  //ElectrodedVHart_Grid[side] = (double*)malloc(sizeof(double)*Ngrid3*Ngrid2*(l1[1]-l1[0]+1));

  /*
  VHart_Boundary[side] = (dcomplex***)malloc(sizeof(dcomplex**)*Ngrid1_e[side]);
  for (n1=0; n1<Ngrid1_e[side]; n1++){
    VHart_Boundary[side][n1] = (dcomplex**)malloc(sizeof(dcomplex*)*Ngrid2);
    for (n2=0; n2<Ngrid2; n2++){
      VHart_Boundary[side][n1][n2] = (dcomplex*)malloc(sizeof(dcomplex)*Ngrid3);
    }
  }
  */

  /* right lead */

  //side  = 1;
  //l1[0] = TRAN_grid_bound[1];
  //l1[1] = Ngrid1 - 1;

  /*
  for (spin=0; spin<=SpinP_switch_e[side]; spin++) {
    ElectrodeDensity_Grid[side][spin] = (double*)malloc(sizeof(double)*Ngrid3*Ngrid2*(l1[1]-l1[0]+1));
  }
  */

  //ElectrodeADensity_Grid[side] = (double*)malloc(sizeof(double)*Ngrid3*Ngrid2*(l1[1]-l1[0]+1));
  //ElectrodedVHart_Grid[side] = (double*)malloc(sizeof(double)*Ngrid3*Ngrid2*(l1[1]-l1[0]+1));

  /*
  VHart_Boundary[side] = (dcomplex***)malloc(sizeof(dcomplex**)*Ngrid1_e[side]);
  for (n1=0; n1<Ngrid1_e[side]; n1++){
    VHart_Boundary[side][n1] = (dcomplex**)malloc(sizeof(dcomplex*)*Ngrid2);
    for (n2=0; n2<Ngrid2; n2++){
      VHart_Boundary[side][n1][n2] = (dcomplex*)malloc(sizeof(dcomplex)*Ngrid3);
    }
  }
  */

  /*******************************************************
   charge density contributed by the left and right sides 
  *******************************************************/

  for (side=0; side<=1; side++){

    if (side==0){
      direction = -1;
      l1[0] = 0;
      l1[1] = TRAN_grid_bound[0];
    }
    else{
      direction = 1;
      l1[0] = TRAN_grid_bound[1];
      l1[1] = Ngrid1-1;
    }

    /* initialize ElectrodeDensity_Grid and ElectrodeADensity_Grid */

    for (spin=0; spin<=SpinP_switch_e[side]; spin++) {
      for (i=0; i<Ngrid3*Ngrid2*(l1[1]-l1[0]+1); i++){
	ElectrodeDensity_Grid[side][spin][i] = 0.0;
      }
    }
    for (i=0; i<Ngrid3*Ngrid2*(l1[1]-l1[0]+1); i++){
      ElectrodeADensity_Grid[side][i] = 0.0;
    }

    /* calculate charge density */
 
    for (n1=l1[0]; n1<=l1[1]; n1++){
      for (n2=0; n2<Ngrid2; n2++){
	for (n3=0; n3<Ngrid3; n3++){

	  GNc = n1*Ngrid2*Ngrid3 + n2*Ngrid3 + n3;
	  Get_Grid_XYZ(GNc, xyz); 

	  for (p2=-1; p2<=1; p2++){
	    for (p3=-1; p3<=1; p3++){
	      for (GA_AN_e=1; GA_AN_e<=atomnum_e[side]; GA_AN_e++){

		const int GA_AN = side==0 ? GA_AN_e : GA_AN_e+Latomnum+Catomnum, wanA = WhatSpecies[GA_AN];
		double delta[3], other[3];

		gidx = (n1-l1[0])*Ngrid2*Ngrid3 + n2*Ngrid3 + n3;
		if (!electrode_orbitals(side,GA_AN,(int[]){direction,p2,p3},xyz,delta,Chi1)) continue;

		/* ElectrodeDensity_Grid. A pair with one atom in the device appears
		   once here, so it counts for both orders of the atoms. */

		for (LB_AN_e=0; LB_AN_e<=FNAN_e[side][GA_AN_e]; LB_AN_e++){

		  const int GB_AN_e = natn_e[side][GA_AN_e][LB_AN_e];
		  const int GB_AN = side==0 ? GB_AN_e : GB_AN_e+Latomnum+Catomnum;
		  const int *image = atv_ijk_e[side][ncn_e[side][GA_AN_e][LB_AN_e]];
		  const int tnoA = Spe_Total_CNO[wanA], tnoB = Spe_Total_CNO[WhatSpecies[GB_AN]];

		  if (image[1]!=0 && image[1]!=-direction) continue;
		  if (!electrode_orbitals(side,GB_AN,(int[]){direction+image[1],p2+image[2],p3+image[3]},
					  xyz,other,Chi2)) continue;

		  for (spin=0; spin<=SpinP_switch; spin++){
		    double sum = 0.0;
		    for (i=0; i<tnoA; i++)
		      for (j=0; j<tnoB; j++)
			sum += DM_e[side][0][spin][GA_AN_e][LB_AN_e][i][j]*Chi1[i]*Chi2[j];
		    if (image[1]!=0) sum *= 2.0;
		    /* the last noncollinear component has the opposite sign */
		    ElectrodeDensity_Grid[side][spin][gidx] += spin==3 ? -sum : sum;
		  }
		}

		/* ElectrodeADensity_Grid */

		xx = 0.5*log(delta[0]*delta[0] + delta[1]*delta[1] + delta[2]*delta[2]);
		ElectrodeADensity_Grid[side][gidx] += 0.5*KumoF( Spe_Num_Mesh_PAO[wanA], xx,
							  Spe_PAO_XV[wanA], Spe_PAO_RV[wanA],
							  Spe_Atomic_Den[wanA]);
	      }
	    }
	  }
	}
      }
    }

  } /* side */

  /*******************************************************
   2D FFT of dDen_Grid_e, which is difference between
   charge density calculated by KS wave functions and 
   the superposition of atomic charge density, of the 
   left and right leads on the bc plane for TRAN_Poisson
  *******************************************************/

  transform_electrodes(dDen_Grid_e,Ngrid2,Ngrid3);

  /*******************************************************
   interpolation of 2D Fourier transformed difference
   charge of the left and right leads on the bc plane for 
   TRAN_Poisson_FFT_Extended
  *******************************************************/

  {
    int ip,Num;
    double x; 
    double *vr,*vi,*xg;

    if      (1.0<fabs(tv[1][1])) ip = 1;
    else if (1.0<fabs(tv[1][2])) ip = 2;
    else if (1.0<fabs(tv[1][3])) ip = 3;

    //printf("ABC0 myid=%2d side=%2d ip=%2d IntNgrid1_e=%2d Ngrid2=%2d Ngrid3=%2d\n",myid,side,ip,IntNgrid1_e[side],Ngrid2,Ngrid3);  

    dDen_IntBoundary = (dcomplex****)malloc(sizeof(dcomplex***)*2);
    for (side=0; side<2; side++) {
      IntNgrid1_e[side] = (int)(fabs((double)TRAN_FFTE_CpyNum*tv_e[side][1][ip]+1.0e-8)/length_gtv[1]);
      dDen_IntBoundary[side] = (dcomplex***)malloc(sizeof(dcomplex**)*IntNgrid1_e[side]);
      for (n1=0; n1<IntNgrid1_e[side]; n1++){
	dDen_IntBoundary[side][n1] = (dcomplex**)malloc(sizeof(dcomplex*)*Ngrid2);
	for (n2=0; n2<Ngrid2; n2++){
	  dDen_IntBoundary[side][n1][n2] = (dcomplex*)malloc(sizeof(dcomplex)*Ngrid3);
	}
      }
    }

    /*
    side = 1;
    IntNgrid1_e[side] = (int)(fabs((double)TRAN_FFTE_CpyNum*tv_e[side][1][ip]+1.0e-8)/length_gtv[1]);

    dDen_IntBoundary[side] = (dcomplex***)malloc(sizeof(dcomplex**)*IntNgrid1_e[side]);
    for (n1=0; n1<IntNgrid1_e[side]; n1++){
      dDen_IntBoundary[side][n1] = (dcomplex**)malloc(sizeof(dcomplex*)*Ngrid2);
      for (n2=0; n2<Ngrid2; n2++){
	dDen_IntBoundary[side][n1][n2] = (dcomplex*)malloc(sizeof(dcomplex)*Ngrid3);
      }
    }
    */

    for (side=0; side<=1; side++){

      vr = (double*)malloc(sizeof(double)*(TRAN_FFTE_CpyNum+2)*Ngrid1_e[side]);
      vi = (double*)malloc(sizeof(double)*(TRAN_FFTE_CpyNum+2)*Ngrid1_e[side]);
      xg = (double*)malloc(sizeof(double)*(TRAN_FFTE_CpyNum+2)*Ngrid1_e[side]);

      for (k2=0; k2<Ngrid2; k2++){
	for (k3=0; k3<Ngrid3; k3++){

          /* set up the 1D data */

          for (i=0; i<(TRAN_FFTE_CpyNum+2); i++){ 

  	    for (n1=0; n1<Ngrid1_e[side]; n1++){
	      vr[n1+i*Ngrid1_e[side]] = VHart_Boundary[side][n1][k2][k3].r;
	      vi[n1+i*Ngrid1_e[side]] = VHart_Boundary[side][n1][k2][k3].i;
	    } 

	    for (n1=0; n1<Ngrid1_e[side]; n1++){
              xg[n1+i*Ngrid1_e[side]] =
                            (double)(n1+i*Ngrid1_e[side])*fabs(tv_e[side][1][ip]/(double)Ngrid1_e[side])
                          - (double)(Ngrid1_e[side]*(TRAN_FFTE_CpyNum+1))*fabs(tv_e[side][1][ip]/(double)Ngrid1_e[side])
                          + Grid_Origin[ip];
	    }
	  }

	  /*
	  if (myid==0 && side==0 && k2==1 && k3==0){
	    for (n1=0; n1<Ngrid1_e[side]*(TRAN_FFTE_CpyNum+2); n1++){
	      printf("A %15.12f %15.12f %15.12f\n",xg[n1],vr[n1],vi[n1]);
	    }
          }
	  */

          /* interpolation */

	  for (n1=0; n1<IntNgrid1_e[side]; n1++){

            x = (double)n1*length_gtv[1] - (double)IntNgrid1_e[side]*length_gtv[1] + Grid_Origin[ip];

            dDen_IntBoundary[side][n1][k2][k3].r = Interpolated_Func(x, xg, vr, (TRAN_FFTE_CpyNum+2)*Ngrid1_e[side]);
            dDen_IntBoundary[side][n1][k2][k3].i = Interpolated_Func(x, xg, vi, (TRAN_FFTE_CpyNum+2)*Ngrid1_e[side]);


	    /*
            if (myid==0 && side==0 && k2==1 && k3==0){
            printf("B %15.12f %15.12f %15.12f\n",
                   x,dDen_IntBoundary[side][n1][k2][k3].r,
                     dDen_IntBoundary[side][n1][k2][k3].i);
	    }
	    */

	  }
	}
      }    

      free(xg);
      free(vi);
      free(vr);

    }
  }

  /****************************************************
    2D FFT of dVHartree of the left and right leads 
    on the bc plane for TRAN_Poisson
  ****************************************************/

  transform_electrodes(dVHart_Grid_e,Ngrid2,Ngrid3);

  /* freeing of arrays */
  free(Chi1);
  free(Chi2);

}




static double Interpolated_Func(double R, double *xg, double *v, int N)
{
  if (R<xg[0] || xg[N-1]<R){
    printf("Interpolated_Func: %g is outside the table.\n", R);
    exit(0);
  }
  return radial_table(N, 0, R, xg, v, 0);
}

static void transform_electrodes(double *const field[2], int n2, int n3)
{
  for (int side=0; side<2; side++){
    const double *rho = field[side];
    for (int i=0; i<Ngrid1_e[side]; i++){
      dcomplex **plane = VHart_Boundary[side][i];
      for (int j=0; j<n2; j++)
        for (int k=0; k<n3; k++)
          plane[j][k] = (dcomplex){*rho++,0.0};
      Grid_FFT_Plane(plane,n2,n3);
    }
  }
}
