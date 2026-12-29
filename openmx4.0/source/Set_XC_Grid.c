#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>
#include <time.h>
#include "openmx_common.h"
#include "mpi.h"
#include "lapack_prototypes.h"
#include "openmx_profile.h"
#include <omp.h>

void Inverse(int n, double **a, double **ia);

enum { XCPoints = 27 };

typedef struct {
  int offset[XCPoints];
  double weight[3][XCPoints];
} XCStencil;

/* The gradient and divergence use the same polynomial interpolation on
   the current grid. The three linear monomials give the derivative rows. */
static void prepare_xc_stencil(XCStencil *stencil, int ng2, int ng3)
{
  const int row[3] = {9, 3, 1};
  double basis[XCPoints][XCPoints], inverse[XCPoints][XCPoints];
  double *a[XCPoints], *ia[XCPoints];
  int p = 0;

  for (int i=-1; i<=1; i++){
    for (int j=-1; j<=1; j++){
      for (int k=-1; k<=1; k++){
        const double x = i*gtv[1][1] + j*gtv[2][1] + k*gtv[3][1];
        const double y = i*gtv[1][2] + j*gtv[2][2] + k*gtv[3][2];
        const double z = i*gtv[1][3] + j*gtv[2][3] + k*gtv[3][3];
        stencil->offset[p] = (i*ng2 + j)*ng3 + k;
        a[p] = basis[p];
        ia[p] = inverse[p];
        const double xp[3] = {1.0, x, x*x};
        const double yp[3] = {1.0, y, y*y};
        const double zp[3] = {1.0, z, z*z};
        for (int q=0; q<XCPoints; q++)
          basis[p][q] = xp[q/9]*yp[(q/3)%3]*zp[q%3];
        p++;
      }
    }
  }
  Inverse(XCPoints-1, a, ia);
  for (int axis=0; axis<3; axis++){
    for (int q=0; q<XCPoints; q++) stencil->weight[axis][q] = inverse[row[axis]][q];
  }
}

static inline int xc_interior(int point, int ng1, int ng2, int ng3, int halo)
{
  const int i = point/(ng2*ng3);
  const int j = (point-i*ng2*ng3)/ng3;
  const int k = point - i*ng2*ng3 - j*ng3;
  return i>=halo && i<ng1-halo && j>=halo && j<ng2-halo && k>=halo && k<ng3-halo;
}

/* Packed densities and grid fields share the same ordered dot product.
   Accumulate into the caller's sums to preserve the order across axes. */
static inline void add_xc_derivative(const double *weight, const int *offset,
                                     const double *up, const double *down,
                                     double *sum0, double *sum1)
{
  for (int q=0; q<XCPoints; q++){
    const int n = offset ? offset[q] : q;
    *sum0 += weight[q]*up[n];
    *sum1 += weight[q]*down[n];
  }
}

/* input argument "SCF_iter" was added by S.Ryee for LDA+U. 
 * This was added so that spin-density XC energy is ignored
 * for SCF_iter>=2 when cFLL or cAMF LDA+U scheme is used. */
void Set_XC_Grid(int SCF_iter, int XC_P_switch, int XC_switch, 
                 double *Den0, double *Den1, 
                 double *Den2, double *Den3,
                 double *Vxc0, double *Vxc1,
                 double *Vxc2, double *Vxc3,
                 double ***dEXC_dGD, 
                 double ***dDen_Grid)
{
  /***********************************************************************************************
   XC_P_switch:
      0  \epsilon_XC (XC energy density)  
      1  \mu_XC      (XC potential)  
      2  \epsilon_XC - \mu_XC
      3  dfxc/d|\nabra n| *|d|\nabra n|/d\nabra n and nabla n

   Switch 3 is implemetend by yshiihara to calculate the
   terms for GGA stress. In this case, the input and output parameters are:
            
   INPUT     Den0 : density of up spin     n_up  
   INPUT     Den1 : density of down spin   n_down
   INPUT     Den2 : theta
   INPUT     Den3 : phi
   OUTPUT    Vxc0 : NULL
   OUTPUT    Vxc1 : NULL
   OUTPUT    Vxc2 : NULL
   OUTPUT    Vxc3 : NULL
   OUTPUT    Axc[2(spin)][3(x,y,z)][My_NumGridD] : dfxc/d|\nabra n| *|d|\nabra n|/d\nabra n
   OUTPUT    dDen_Grid[2(spin)][3(x,y,z)][My_NumGridD] : dn/dx, dn/dy, dn/dz 
  ***********************************************************************************************/

  int MN, Ng1=0, Ng2=0, Ng3=0;
  double den_min=1.0e-14; 
  double Ec_unif[1],Vc_unif[2],Exc[2],Vxc[2];
  double Ex[2],Ec[2];  
  double Ex_unif[1],Vx_unif[2],tot_den;
  double ED[2],GDENS[3][2];
  double DEXDD[2],DECDD[2];
  double DEXDGD[3][2],DECDGD[3][2];
  double tmp0,tmp1;
  double cot,sit,sip,cop,phi,theta;
  XCStencil stencil;
  double *work = NULL;
  double *fields[2][3], **scratch[2] = {fields[0], fields[1]};
  double timer = OpenMX_StartTimer(0);

  /* Each point consumes both spin gradients before writing its derivative.
     The divergence starts after the parallel loop. Caller-owned gradients
     and derivatives (e.g. stress) must remain separate. */
  if (XC_switch==4 && (!dDen_Grid || (XC_P_switch!=0 && !dEXC_dGD))){
    const size_t points = My_NumGridD ? My_NumGridD : 1;
    if (points<=SIZE_MAX/(6*sizeof(double))) work = malloc(points*6*sizeof(double));
    if (!work){
      fprintf(stderr, "Cannot allocate the exchange-correlation workspace.\n");
      MPI_Abort(mpi_comm_level1, EXIT_FAILURE);
      exit(EXIT_FAILURE);
    }
    for (int spin=0; spin<2; spin++)
      for (int axis=0; axis<3; axis++)
        fields[spin][axis] = work + points*(3*spin+axis);
    if (!dDen_Grid) dDen_Grid = scratch;
    if (!dEXC_dGD && XC_P_switch!=0) dEXC_dGD = scratch;
  }
  OpenMX_StopTimer(PROFILE_XC_WORKSPACE, timer, 0);

  if (XC_switch==4){
    timer = OpenMX_StartTimer(0);
    Ng1 = Max_Grid_Index_D[1] - Min_Grid_Index_D[1] + 1;
    Ng2 = Max_Grid_Index_D[2] - Min_Grid_Index_D[2] + 1;
    Ng3 = Max_Grid_Index_D[3] - Min_Grid_Index_D[3] + 1;

    /* Avoid an inversion on partitions without active interior points. */
    for (MN=0; MN<My_NumGridD; MN++){
      if (den_min<Den0[MN]+Den1[MN] && xc_interior(MN, Ng1, Ng2, Ng3, 1)){
        prepare_xc_stencil(&stencil, Ng2, Ng3);
        break;
      }
    }

#pragma omp parallel for schedule(static,256)
    for (MN=0; MN<My_NumGridD; MN++){
      if (den_min<Den0[MN]+Den1[MN] && xc_interior(MN, Ng1, Ng2, Ng3, 1)){
        double up[XCPoints], down[XCPoints];
        for (int q=0; q<XCPoints; q++){
          const int n = MN + stencil.offset[q];
          up[q] = Den0[n];
          down[q] = Den1[n];
          if (PCC_switch==1){
            up[q] += PCCDensity_Grid_D[0][n];
            down[q] += PCCDensity_Grid_D[1][n];
          }
        }
        for (int axis=0; axis<3; axis++){
          double sum0 = 0.0, sum1 = 0.0;
          add_xc_derivative(stencil.weight[axis], NULL, up, down, &sum0, &sum1);
          dDen_Grid[0][axis][MN] = sum0;
          dDen_Grid[1][axis][MN] = sum1;
        }
      }
      else {
        for (int axis=0; axis<3; axis++){
          dDen_Grid[0][axis][MN] = dDen_Grid[1][axis][MN] = 0.0;
        }
      }
    }
    OpenMX_StopTimer(PROFILE_XC_GRADIENT, timer, 0);
  }

  /* Spread high-density regions over the team without splitting points. */
  timer = OpenMX_StartTimer(0);
#pragma omp parallel for schedule(static,256) private(tot_den,tmp0,tmp1,ED,Exc,Ex,Ec,Ec_unif,Vc_unif,Vxc,Ex_unif,Vx_unif,GDENS,DEXDD,DECDD,DEXDGD,DECDGD)
    for (MN=0; MN<My_NumGridD; MN++){

      switch (XC_switch){
        
	/******************************************************************
         LDA (Ceperly-Alder)

         constructed by Ceperly and Alder,
         ref.
         D. M. Ceperley, Phys. Rev. B18, 3126 (1978)
         D. M. Ceperley and B. J. Alder, Phys. Rev. Lett., 45, 566 (1980) 

         and parametrized by Perdew and Zunger.
         ref.
         J. Perdew and A. Zunger, Phys. Rev. B23, 5048 (1981)
	******************************************************************/
        
      case 1:
        
	tot_den = Den0[MN] + Den1[MN];

	/* partial core correction */
	if (PCC_switch==1) {
	  tot_den += PCCDensity_Grid_D[0][MN] + PCCDensity_Grid_D[1][MN];
	}

	tmp0 = XC_Ceperly_Alder(tot_den,XC_P_switch);

	Vxc0[MN] = tmp0;
	Vxc1[MN] = tmp0;
        
	break;

	/******************************************************************
         LSDA-CA (Ceperly-Alder)

         constructed by Ceperly and Alder,
         ref.
         D. M. Ceperley, Phys. Rev. B18, 3126 (1978)
         D. M. Ceperley and B. J. Alder, Phys. Rev. Lett., 45, 566 (1980) 

         and parametrized by Perdew and Zunger.
         ref.
         J. Perdew and A. Zunger, Phys. Rev. B23, 5048 (1981)
	******************************************************************/

      case 2:

	ED[0] = Den0[MN];
	ED[1] = Den1[MN];

	/* partial core correction */
	if (PCC_switch==1) {
	  ED[0] += PCCDensity_Grid_D[0][MN];
	  ED[1] += PCCDensity_Grid_D[1][MN];
	}

	XC_CA_LSDA(SCF_iter, ED[0], ED[1], Exc, Ex, Ec, XC_P_switch);

	Vxc0[MN] = Exc[0];
	Vxc1[MN] = Exc[1];

	break;

	/******************************************************************
         LSDA-PW (PW92)

         ref.
         J.P.Perdew and Yue Wang, Phys. Rev. B45, 13244 (1992) 
	******************************************************************/

      case 3:

	ED[0] = Den0[MN];
	ED[1] = Den1[MN];

	/* partial core correction */
	if (PCC_switch==1) {
	  ED[0] += PCCDensity_Grid_D[0][MN];
	  ED[1] += PCCDensity_Grid_D[1][MN];
	}

	if ((ED[0]+ED[1])<den_min){
	  Vxc0[MN] = 0.0;
	  Vxc1[MN] = 0.0;
	}
	else{

	  if (XC_P_switch==0){

	    XC_PW92C(SCF_iter,ED,Ec_unif,Vc_unif);

	    Vxc[0] = Vc_unif[0];
	    Vxc[1] = Vc_unif[1];
	    Exc[0] = Ec_unif[0];

            if((dc_Type==3 || dc_Type==4) && SCF_iter>1){  /* for LDA+U with cFLL by S.Ryee */
  	      XC_EX(1,ED[0]+ED[1],ED,Ex_unif,Vx_unif);
	      Vxc[0] = Vxc[0] + Vx_unif[0];
	      Exc[1] = 2.0*((ED[0]+ED[1])/2.0)*Ex_unif[0];

	      XC_EX(1,ED[0]+ED[1],ED,Ex_unif,Vx_unif);
	      Vxc[1] += Vx_unif[0];
	      Exc[1] += 2.0*((ED[0]+ED[1])/2.0)*Ex_unif[0];
            }
            else{
  	      XC_EX(1,2.0*ED[0],ED,Ex_unif,Vx_unif);
	      Vxc[0] = Vxc[0] + Vx_unif[0];
	      Exc[1] = 2.0*ED[0]*Ex_unif[0];

	      XC_EX(1,2.0*ED[1],ED,Ex_unif,Vx_unif);
	      Vxc[1] += Vx_unif[0];
	      Exc[1] += 2.0*ED[1]*Ex_unif[0];
            }

	    Exc[1] = 0.5*Exc[1]/(ED[0]+ED[1]);

	    Vxc0[MN] = Exc[0] + Exc[1];
	    Vxc1[MN] = Exc[0] + Exc[1];
	  }

	  else if (XC_P_switch==1){
	    XC_PW92C(SCF_iter,ED,Ec_unif,Vc_unif);
	    Vxc0[MN] = Vc_unif[0];
	    Vxc1[MN] = Vc_unif[1];
           
            if((dc_Type==3 || dc_Type==4) && SCF_iter>1){  /* for LDA+U with cFLL by S.Ryee */
	      XC_EX(1,ED[0]+ED[1],ED,Ex_unif,Vx_unif);
	      Vxc0[MN] = Vxc0[MN] + Vx_unif[0];

	      XC_EX(1,ED[0]+ED[1],ED,Ex_unif,Vx_unif);
	      Vxc1[MN] = Vxc1[MN] + Vx_unif[0];
            }
            else{
	      XC_EX(1,2.0*ED[0],ED,Ex_unif,Vx_unif);
	      Vxc0[MN] = Vxc0[MN] + Vx_unif[0];

	      XC_EX(1,2.0*ED[1],ED,Ex_unif,Vx_unif);
	      Vxc1[MN] = Vxc1[MN] + Vx_unif[0];
            }

	  }

	  else if (XC_P_switch==2){

	    XC_PW92C(SCF_iter,ED,Ec_unif,Vc_unif);

	    Vxc[0] = Vc_unif[0];
	    Vxc[1] = Vc_unif[1];
	    Exc[0] = Ec_unif[0];

            if((dc_Type==3 || dc_Type==4) && SCF_iter>1){  /* for LDA+U with cFLL by S.Ryee */
	      XC_EX(1,ED[0]+ED[1],ED,Ex_unif,Vx_unif);
	      Vxc[0]  = Vxc[0] + Vx_unif[0];
	      Exc[1]  = 2.0*((ED[0]+ED[1])/2.0)*Ex_unif[0];

	      XC_EX(1,ED[0]+ED[1],ED,Ex_unif,Vx_unif);
	      Vxc[1] += Vx_unif[0];
	      Exc[1] += 2.0*((ED[0]+ED[1])/2.0)*Ex_unif[0];
            }
            else{
	      XC_EX(1,2.0*ED[0],ED,Ex_unif,Vx_unif);
	      Vxc[0]  = Vxc[0] + Vx_unif[0];
	      Exc[1]  = 2.0*ED[0]*Ex_unif[0];

	      XC_EX(1,2.0*ED[1],ED,Ex_unif,Vx_unif);
	      Vxc[1] += Vx_unif[0];
	      Exc[1] += 2.0*ED[1]*Ex_unif[0];
            }

	    Exc[1] = 0.5*Exc[1]/(ED[0]+ED[1]);

	    Vxc0[MN] = Exc[0] + Exc[1] - Vxc[0];
	    Vxc1[MN] = Exc[0] + Exc[1] - Vxc[1];
	  }
	}

	break;

	/******************************************************************
         GGA-PBE
         ref.
         J. P. Perdew, K. Burke, and M. Ernzerhof,
         Phys. Rev. Lett. 77, 3865 (1996).
	******************************************************************/

      case 4:

	/****************************************************
         ED[0]       density of up spin:     n_up   
         ED[1]       density of down spin:   n_down

         GDENS[0][0] derivative (x) of density of up spin
         GDENS[1][0] derivative (y) of density of up spin
         GDENS[2][0] derivative (z) of density of up spin
         GDENS[0][1] derivative (x) of density of down spin
         GDENS[1][1] derivative (y) of density of down spin
         GDENS[2][1] derivative (z) of density of down spin

         DEXDD[0]    d(fx)/d(n_up) 
         DEXDD[1]    d(fx)/d(n_down) 
         DECDD[0]    d(fc)/d(n_up) 
         DECDD[1]    d(fc)/d(n_down) 

         n'_up_x   = d(n_up)/d(x)
         n'_up_y   = d(n_up)/d(y)
         n'_up_z   = d(n_up)/d(z)
         n'_down_x = d(n_down)/d(x)
         n'_down_y = d(n_down)/d(y)
         n'_down_z = d(n_down)/d(z)
       
         DEXDGD[0][0] d(fx)/d(n'_up_x) 
         DEXDGD[1][0] d(fx)/d(n'_up_y) 
         DEXDGD[2][0] d(fx)/d(n'_up_z) 
         DEXDGD[0][1] d(fx)/d(n'_down_x) 
         DEXDGD[1][1] d(fx)/d(n'_down_y) 
         DEXDGD[2][1] d(fx)/d(n'_down_z) 

         DECDGD[0][0] d(fc)/d(n'_up_x) 
         DECDGD[1][0] d(fc)/d(n'_up_y) 
         DECDGD[2][0] d(fc)/d(n'_up_z) 
         DECDGD[0][1] d(fc)/d(n'_down_x) 
         DECDGD[1][1] d(fc)/d(n'_down_y) 
         DECDGD[2][1] d(fc)/d(n'_down_z) 
	****************************************************/

	ED[0] = Den0[MN];
	ED[1] = Den1[MN];

	if ((ED[0]+ED[1])<den_min){

          if (XC_P_switch!=3){
  	    Vxc0[MN] = 0.0;
	    Vxc1[MN] = 0.0;
	  }

	  /* later add its derivatives */
	  if (XC_P_switch!=0){
	    dEXC_dGD[0][0][MN] = 0.0;
	    dEXC_dGD[0][1][MN] = 0.0;
	    dEXC_dGD[0][2][MN] = 0.0;

	    dEXC_dGD[1][0][MN] = 0.0;
	    dEXC_dGD[1][1][MN] = 0.0;
	    dEXC_dGD[1][2][MN] = 0.0;
	  }
	}
     
	else{

	  GDENS[0][0] = dDen_Grid[0][0][MN];
	  GDENS[1][0] = dDen_Grid[0][1][MN];
	  GDENS[2][0] = dDen_Grid[0][2][MN];
	  GDENS[0][1] = dDen_Grid[1][0][MN];
	  GDENS[1][1] = dDen_Grid[1][1][MN];
	  GDENS[2][1] = dDen_Grid[1][2][MN];

	  if (PCC_switch==1) {
	    ED[0] += PCCDensity_Grid_D[0][MN];
	    ED[1] += PCCDensity_Grid_D[1][MN];
	  }

	  XC_PBE(SCF_iter, ED, GDENS, Exc, DEXDD, DECDD, DEXDGD, DECDGD);

	  /* XC energy density */
	  if      (XC_P_switch==0){
	    Vxc0[MN] = Exc[0] + Exc[1];
	    Vxc1[MN] = Exc[0] + Exc[1];
	  }

	  /* XC potential */
	  else if (XC_P_switch==1){
	    Vxc0[MN] = DEXDD[0] + DECDD[0];
	    Vxc1[MN] = DEXDD[1] + DECDD[1];
	  }

	  /* XC energy density - XC potential */
	  else if (XC_P_switch==2){
	    Vxc0[MN] = Exc[0] + Exc[1] - DEXDD[0] - DECDD[0];
	    Vxc1[MN] = Exc[0] + Exc[1] - DEXDD[1] - DECDD[1];
	  }

	  /* later add its derivatives */
	  if (XC_P_switch!=0){
	    dEXC_dGD[0][0][MN] = DEXDGD[0][0] + DECDGD[0][0];
	    dEXC_dGD[0][1][MN] = DEXDGD[1][0] + DECDGD[1][0];
	    dEXC_dGD[0][2][MN] = DEXDGD[2][0] + DECDGD[2][0];

	    dEXC_dGD[1][0][MN] = DEXDGD[0][1] + DECDGD[0][1];
	    dEXC_dGD[1][1][MN] = DEXDGD[1][1] + DECDGD[1][1];
	    dEXC_dGD[1][2][MN] = DEXDGD[2][1] + DECDGD[2][1];
	  }

	}
	
	break;
	
      } /* switch(XC_switch) */
    }   /* MN */

  /****************************************************
        calculate the second part of XC potential
               when GGA and XC_P_switch!=0
  ****************************************************/

  OpenMX_StopTimer(PROFILE_XC_FUNCTIONAL, timer, 0);
  if (XC_switch==4 && (XC_P_switch==1 || XC_P_switch==2)){
    timer = OpenMX_StartTimer(0);

    /* Divergence uses a second layer of neighbors. */
#pragma omp parallel for schedule(static,256)
    for (MN=0; MN<My_NumGridD; MN++){
      if (!(den_min<Den0[MN]+Den1[MN])) continue;
      if (!xc_interior(MN, Ng1, Ng2, Ng3, 2)){
        Vxc0[MN] = 0.0;
        Vxc1[MN] = 0.0;
        continue;
      }
      double sum0 = 0.0, sum1 = 0.0;
      for (int axis=0; axis<3; axis++){
        add_xc_derivative(stencil.weight[axis], stencil.offset,
                          dEXC_dGD[0][axis]+MN, dEXC_dGD[1][axis]+MN,
                          &sum0, &sum1);
      }
      if (XC_P_switch==1){
        Vxc0[MN] -= sum0;
        Vxc1[MN] -= sum1;
      }
      else {
        Vxc0[MN] += sum0;
        Vxc1[MN] += sum1;
      }
    }
    OpenMX_StopTimer(PROFILE_XC_DIVERGENCE, timer, 0);
  }

  /****************************************************
            In case of non-collinear spin DFT 
  ****************************************************/

  if (SpinP_switch==3 && (XC_P_switch==1 || XC_P_switch==2)){

#pragma omp parallel for schedule(static) private(tmp0,tmp1,theta,phi,sit,cot,sip,cop)
      for (MN=0; MN<My_NumGridD; MN++){
	tmp0 = 0.5*(Vxc0[MN] + Vxc1[MN]);
	tmp1 = 0.5*(Vxc0[MN] - Vxc1[MN]);
	theta = Den2[MN];
	phi   = Den3[MN];

	sit = sin(theta);
	cot = cos(theta);
	sip = sin(phi);
	cop = cos(phi);

        /*******************************************************************
           Since Set_XC_Grid is called as  
           
           XC_P_switch = 1;
           Set_XC_Grid( XC_P_switch, 1,
                        ADensity_Grid_D, ADensity_Grid_D,
                        ADensity_Grid_D, ADensity_Grid_D,
                        RefVxc_Grid_D,   RefVxc_Grid_D,
                        RefVxc_Grid_D,   RefVxc_Grid_D );

           XC_P_switch = 0;
           Set_XC_Grid( XC_P_switch, 1,
                        ADensity_Grid_D, ADensity_Grid_D,
                        ADensity_Grid_D, ADensity_Grid_D,
                        RefVxc_Grid_D,   RefVxc_Grid_D,
                        RefVxc_Grid_D,   RefVxc_Grid_D );

           from Force.c and Total_Energy.c, respectively, 

           data have to be stored in order of Vxc3, Vxc2, Vxc1, and Vxc0.
           Note that only Vxc0 will be used for those calling. 
        ********************************************************************/

        const double transverse = tmp1*sit;
        const double longitudinal = tmp1*cot;
        Vxc3[MN] = -transverse*sip;
        Vxc2[MN] = transverse*cop;
        Vxc1[MN] = tmp0-longitudinal;
        Vxc0[MN] = tmp0+longitudinal;
      }
  }

  /****************************************************
                 freeing of arrays
  ****************************************************/

  timer = OpenMX_StartTimer(0);
  free(work);
  OpenMX_StopTimer(PROFILE_XC_RELEASE, timer, 0);

}




void Inverse(int n, double **a, double **ia)
{
  int method_flag=1;

  if (method_flag==0){

  /****************************************************
                  LU decomposition
                      0 to n
   NOTE:
   This routine does not consider the reduction of rank
  ****************************************************/

  int i,j,k;
  double w;
  double *x,*y;
  double **da;

  /***************************************************
    allocation of arrays: 

     x[List_YOUSO[38]]
     y[List_YOUSO[38]]
     da[List_YOUSO[38]][List_YOUSO[38]]
  ***************************************************/

  x = (double*)malloc(sizeof(double)*List_YOUSO[38]);
  y = (double*)malloc(sizeof(double)*List_YOUSO[38]);
  for (i=0; i<List_YOUSO[38]; i++){
    x[i] = 0.0;
    y[i] = 0.0;
  }

  da = (double**)malloc(sizeof(double*)*List_YOUSO[38]);
  for (i=0; i<List_YOUSO[38]; i++){
    da[i] = (double*)malloc(sizeof(double)*List_YOUSO[38]);
    for (j=0; j<List_YOUSO[38]; j++){
      da[i][j] = 0.0;
    }
  }

  /* start calc. */

  if (n==-1){
    for (i=0; i<List_YOUSO[38]; i++){
      for (j=0; j<List_YOUSO[38]; j++){
	a[i][j] = 0.0;
      }
    }
  }
  else{
    for (i=0; i<=n; i++){
      for (j=0; j<=n; j++){
	da[i][j] = a[i][j];
      }
    }

    /****************************************************
                     LU factorization
    ****************************************************/

    for (k=0; k<=n-1; k++){
      w = 1.0/a[k][k];
      for (i=k+1; i<=n; i++){
	a[i][k] = w*a[i][k];
	for (j=k+1; j<=n; j++){
	  a[i][j] = a[i][j] - a[i][k]*a[k][j];
	}
      }
    }

    for (k=0; k<=n; k++){

      /****************************************************
                             Ly = b
      ****************************************************/

      for (i=0; i<=n; i++){
	if (i==k)
	  y[i] = 1.0;
	else
	  y[i] = 0.0;
	for (j=0; j<=i-1; j++){
	  y[i] = y[i] - a[i][j]*y[j];
	}
      }

      /****************************************************
                             Ux = y 
      ****************************************************/

      for (i=n; 0<=i; i--){
	x[i] = y[i];
	for (j=n; (i+1)<=j; j--){
	  x[i] = x[i] - a[i][j]*x[j];
	}
	x[i] = x[i]/a[i][i];
	ia[i][k] = x[i];
      }
    }

    for (i=0; i<=n; i++){
      for (j=0; j<=n; j++){
	a[i][j] = da[i][j];
      }
    }
  }

  /***************************************************
    freeing of arrays: 

     x[List_YOUSO[38]]
     y[List_YOUSO[38]]
     da[List_YOUSO[38]][List_YOUSO[38]]
  ***************************************************/

  free(x);
  free(y);

  for (i=0; i<List_YOUSO[38]; i++){
    free(da[i]);
  }
  free(da);

  }
  
  else if (method_flag==1){

    int i,j,M,N,LDA,INFO;
    int *IPIV,LWORK;
    double *A,*WORK;

    A = (double*)malloc(sizeof(double)*(n+2)*(n+2));
    WORK = (double*)malloc(sizeof(double)*(n+2));
    IPIV = (int*)malloc(sizeof(int)*(n+2));

    for (i=0; i<=n; i++){
      for (j=0; j<=n; j++){
        A[i*(n+1)+j] = a[i][j];
      }
    }

    M = n + 1;
    N = M;
    LDA = M;
    LWORK = M;

    F77_NAME(dgetrf,DGETRF)( &M, &N, A, &LDA, IPIV, &INFO);
    F77_NAME(dgetri,DGETRI)( &N, A, &LDA, IPIV, WORK, &LWORK, &INFO);

    for (i=0; i<=n; i++){
      for (j=0; j<=n; j++){
        ia[i][j] = A[i*(n+1)+j];
      }
    }

    free(A);
    free(WORK);
    free(IPIV);
  }

  else if (method_flag==2){

    int N,i,j,k;
    double *A,*B,*ko;
    double sum;

    N = n + 1;

    A = (double*)malloc(sizeof(double)*(N+2)*(N+2));
    B = (double*)malloc(sizeof(double)*(N+2)*(N+2));
    ko = (double*)malloc(sizeof(double)*(N+2));

    for (i=0; i<N; i++){
      for (j=0; j<N; j++){
        A[j*N+i] = a[i][j];
      }
    }

    Eigen_lapack3(A, ko, N, N); 

    for (i=0; i<N; i++){
      ko[i] = 1.0/(ko[i]+1.0e-13);
    } 

    for (i=0; i<N; i++){
      for (j=0; j<N; j++){
        B[i*N+j] = A[i*N+j]*ko[i];
      }
    }

    for (i=0; i<N; i++){
      for (j=0; j<N; j++){
        ia[i][j] = 0.0;
      }
    }

    for (i=0; i<N; i++){
      for (j=0; j<N; j++){
        sum = 0.0;
	for (k=0; k<N; k++){
	  sum += A[k*N+i]*B[k*N+j];
	}
        ia[i][j] = sum;
      }
    }

    free(A);
    free(B);
    free(ko);
  }
}
