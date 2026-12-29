/**********************************************************************
  Set_Vpot.c:

    Set_Vpot.c is a subroutine to calculate the value of local potential
    on each grid point.

  Log of Set_Vpot.c:

     22/Nov/2001  Released by T. Ozaki

***********************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include "openmx_common.h"
#include "mpi.h"
#include <omp.h>
#include "atom_grid.h"
#include "mixing_grid.h"
#include "grid_potential.h"
#include "fft_grid.h"
#include "openmx_profile.h"


static void Make_VNA_Grid();


void Set_Vpot(int MD_iter,
              int SCF_iter, 
              int SCF_iter0,
              int TRAN_Poisson_flag2,
              int XC_P_switch)
{
  /****************************************************
        XC_P_switch:
            0  \epsilon_XC (XC energy density)  
            1  \mu_XC      (XC potential)  
            2  \epsilon_XC - \mu_XC
  ****************************************************/

  int i,j,k,n,spin,BN,DN,ct_AN;
  int BN_AB;
  int N3[4],Ng1,Ng2,Ng3;
  double Cxyz[4],dx,dy,dz,xc,yc,zc;
  int numprocs,myid;

  /* MPI */
  MPI_Comm_size(mpi_comm_level1,&numprocs);
  MPI_Comm_rank(mpi_comm_level1,&myid);

  /****************************************************
                       Vxc on grid
  ****************************************************/

  double timer = OpenMX_StartTimer(0);
  Set_XC_Grid(SCF_iter,XC_P_switch,XC_switch,
	      Density_Grid_D[0],Density_Grid_D[1],
	      Density_Grid_D[2],Density_Grid_D[3],
	      Vxc_Grid_D[0], Vxc_Grid_D[1],
	      Vxc_Grid_D[2], Vxc_Grid_D[3],
	      NULL,NULL);

  OpenMX_StopTimer(PROFILE_POTENTIAL_XC, timer, 0);
  timer = OpenMX_StartTimer(0);
  /* copy Vxc_Grid_D to Vxc_Grid_B */

  Ng1 = Max_Grid_Index_D[1] - Min_Grid_Index_D[1] + 1;
  Ng2 = Max_Grid_Index_D[2] - Min_Grid_Index_D[2] + 1;
  Ng3 = Max_Grid_Index_D[3] - Min_Grid_Index_D[3] + 1;

  for (n=0; n<Num_Rcv_Grid_B2D[myid]; n++){
    DN = Index_Rcv_Grid_B2D[myid][n];
    BN = Index_Snd_Grid_B2D[myid][n];

    i = DN/(Ng2*Ng3);
    j = (DN-i*Ng2*Ng3)/Ng3;
    k = DN - i*Ng2*Ng3 - j*Ng3; 

    if ( !(i<=1 || (Ng1-2)<=i || j<=1 || (Ng2-2)<=j || k<=1 || (Ng3-2)<=k)){
      for (spin=0; spin<=SpinP_switch; spin++){
	Vxc_Grid_B[spin][BN] = Vxc_Grid_D[spin][DN];
      }
    }
  }

  OpenMX_StopTimer(PROFILE_POTENTIAL_MAP, timer, 0);
  timer = OpenMX_StartTimer(0);
  if (SCF_iter<=2 && ProExpn_VNA==0) Make_VNA_Grid();

  /****************************************************
                external electric field
  ****************************************************/

  if ( SCF_iter<=2 && E_Field_switch==1 ){

    /* the center of the system */

    xc = 0.0;
    yc = 0.0;
    zc = 0.0;

    for (ct_AN=1; ct_AN<=atomnum; ct_AN++){
      xc += Gxyz[ct_AN][1];
      yc += Gxyz[ct_AN][2];
      zc += Gxyz[ct_AN][3];
    }

    xc = xc/(double)atomnum;
    yc = yc/(double)atomnum;
    zc = zc/(double)atomnum;

    /* calculate VEF_Grid in the partition B */

    const size_t first = FFT_LineStart(myid, numprocs, Ngrid1, Ngrid3);

    for (BN_AB=0; BN_AB<My_NumGridB_AB; BN_AB++){
       
      const size_t point = first+BN_AB;
      const size_t line = point/Ngrid3;
      i = (int)(line/Ngrid2);
      j = (int)(line%Ngrid2);
      k = (int)(point%Ngrid3);

      Find_CGrids(1,i,j,k,Cxyz,N3);
      i = N3[1];
      j = N3[2];
      k = N3[3];

      dx = (double)i*length_gtv[1] + Grid_Origin[1] - xc;
      dy = (double)j*length_gtv[2] + Grid_Origin[2] - yc;
      dz = (double)k*length_gtv[3] + Grid_Origin[3] - zc;
      VEF_Grid_B[BN_AB] = dx*E_Field[0] + dy*E_Field[1] + dz*E_Field[2];
    } 

    /* MPI: from the partitions B to C */
    Data_Grid_Copy_B2C_1( VEF_Grid_B, VEF_Grid );
 
  } /* if ( SCF_iter<=2 && E_Field_switch==1 ) */

  /****************************************************
                         Sum
  ****************************************************/

  OpenMX_StopTimer(PROFILE_POTENTIAL_FIELDS, timer, 0);
  timer = OpenMX_StartTimer(0);
  for (spin=0; spin<=SpinP_switch; spin++){
    for (int point=0; point<My_NumGridB_AB; point++){
      Vpot_Grid_B[spin][point] = grid_potential(spin, point, dVHart_Grid_B,
                                  Vxc_Grid_B[spin], VNA_Grid_B, VEF_Grid_B);
    }
  }

  OpenMX_StopTimer(PROFILE_POTENTIAL_COMBINE, timer, 0);
  if (Mixing_switch==7){
    for (spin=0; spin<Mixing_Grid_Channels(); spin++)
      FFT_Density(6+spin,ReVKSk[0][spin],ImVKSk[0][spin]);
    Mixing_V(MD_iter,SCF_iter,SCF_iter0);
  }

  /******************************************************
             MPI: from the partitions B to C
  ******************************************************/

  timer = OpenMX_StartTimer(0);
  Data_Grid_Copy_B2C_2( Vpot_Grid_B, Vpot_Grid );
  OpenMX_StopTimer(PROFILE_POTENTIAL_TRANSFER, timer, 0);

}



void Make_VNA_Grid()
{
  static int firsttime=1;
  unsigned long long int GNc;
  int Mc_AN,Gc_AN,GRc,Nc,MN,Cwan;
  double Cxyz[4],r,dx,dy,dz;
  double Stime_atom,Etime_atom;
  int OMPID,Nthrds,Nprocs;

  AtomGrid grid;
  atom_grid_init(&grid, 1, firsttime ? "Set_Vpot: atom grids and A2B" : NULL);
  firsttime = 0;
  double **AtomVNA_Grid = grid.atom[0];

  /* calculation of AtomVNA_Grid */

  for (MN=0; MN<My_NumGridC; MN++) VNA_Grid[MN] = 0.0;

  for (Mc_AN=1; Mc_AN<=Matomnum; Mc_AN++){

    dtime(&Stime_atom);

    Gc_AN = M2G[Mc_AN];    
    Cwan = WhatSpecies[Gc_AN];

#pragma omp parallel shared(AtomVNA_Grid,GridN_Atom,atv,Gxyz,Gc_AN,Cwan,Mc_AN,GridListAtom,CellListAtom) private(OMPID,Nthrds,Nprocs,Nc,GNc,GRc,Cxyz,dx,dy,dz,r)
    {

      OMPID = omp_get_thread_num();
      Nthrds = omp_get_num_threads();
      Nprocs = omp_get_num_procs();

      for (Nc=OMPID*GridN_Atom[Gc_AN]/Nthrds; Nc<(OMPID+1)*GridN_Atom[Gc_AN]/Nthrds; Nc++){

	GNc = GridListAtom[Mc_AN][Nc];
	GRc = CellListAtom[Mc_AN][Nc];

	Get_Grid_XYZ(GNc,Cxyz);
	dx = Cxyz[1] + atv[GRc][1] - Gxyz[Gc_AN][1];
	dy = Cxyz[2] + atv[GRc][2] - Gxyz[Gc_AN][2];
	dz = Cxyz[3] + atv[GRc][3] - Gxyz[Gc_AN][3];

	r = sqrt(dx*dx + dy*dy + dz*dz);
	AtomVNA_Grid[Mc_AN][Nc] = VNAF(Cwan,r);
      }

#pragma omp flush(AtomVNA_Grid)

    } /* #pragma omp parallel */

    dtime(&Etime_atom);
    time_per_atom[Gc_AN] += Etime_atom - Stime_atom;

  } /* Mc_AN */

  /* The neutral-atom potential includes all periodic images. */
  atom_grid_sum(&grid, &VNA_Grid_B, 1);
  atom_grid_free(&grid);

  /******************************************************
           MPI: from the partitions B to C
  ******************************************************/

  Data_Grid_Copy_B2C_1( VNA_Grid_B, VNA_Grid );
}
