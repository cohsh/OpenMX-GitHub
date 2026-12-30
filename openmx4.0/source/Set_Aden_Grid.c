/**********************************************************************
  Set_Aden_Grid.c:

     Set_Aden_Grid.c is a subroutine to calculate a charge density 
     superposed atomic densities on grid.

  Log of Set_Aden_Grid.c:

     22/Nov/2001  Released by T.Ozaki

***********************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include "openmx_common.h"
#include "mpi.h"
#include <omp.h>
#include "atom_grid.h"


void atom_grid_sample(AtomGrid *grid, enum AtomGridField field)
{
  static char *labels[] = {"Set_Aden_Grid: atom grids and A2B", "Set_Vpot: atom grids and A2B"};
  int core = field==AtomicDensity && PCC_switch==1;
  atom_grid_init(grid,1+core,labels[field]);
  labels[field] = NULL;

  for (int atom=1; atom<=Matomnum; atom++){
    double start, end;
    dtime(&start);
    int center = M2G[atom], species = WhatSpecies[center];
#pragma omp parallel for schedule(static)
    for (int point=0; point<GridN_Atom[center]; point++){
      double d[3];
      atom_grid_displacement(atom,point,d);
      double r2 = d[0]*d[0]+d[1]*d[1]+d[2]*d[2];
      if (field==NeutralPotential) grid->atom[0][atom][point] = VNAF(species,sqrt(r2));
      else {
        double x = 0.5*log(r2);
        grid->atom[0][atom][point] = KumoF(Spe_Num_Mesh_PAO[species],x,Spe_PAO_XV[species],
                                          Spe_PAO_RV[species],Spe_Atomic_Den[species]);
        if (core)
          grid->atom[1][atom][point] = KumoF(Spe_Num_Mesh_VPS[species],x,Spe_VPS_XV[species],
                                            Spe_VPS_RV[species],Spe_Atomic_PCC[species]);
      }
    }
    dtime(&end);
    time_per_atom[center] += end-start;
  }
}

double Set_Aden_Grid()
{
  /****************************************************
          Densities by the atomic superposition
                   densities on grids
  ****************************************************/

  int Gc_AN,GRc,spe,BN,LN,ID;
  double DenA,DenA0;
  double Nele,Nu,Nd,ocupcy_u,ocupcy_d;
  double rho,mag,magx,magy,magz,theta,phi;
  double TStime,TEtime;
  dtime(&TStime);

  AtomGrid grid;
  atom_grid_sample(&grid,AtomicDensity);
  atom_grid_exchange(&grid);

  /******************************************************
   superposition of atomic densities and PCC densities
   in the partition B.

   for spin non-collinear
   1. set rho, mx, my, mz
   2. later calculate theta and phi 
   3. n_up = (rho+m)/2 
      n_dn = (rho-m)/2 
  ******************************************************/

  /* initialize arrays */

  for (BN=0; BN<My_NumGridB_AB; BN++){
    ADensity_Grid_B[BN] = 0.0;
  }

  if (SpinP_switch==3){
    for (BN=0; BN<My_NumGridB_AB; BN++){
      Density_Grid_B[0][BN] = 0.0;
      Density_Grid_B[1][BN] = 0.0;
      Density_Grid_B[2][BN] = 0.0;
      Density_Grid_B[3][BN] = 0.0;
    }
  }
  else{ 
    for (BN=0; BN<My_NumGridB_AB; BN++){
      Density_Grid_B[0][BN] = 0.0;
      Density_Grid_B[1][BN] = 0.0;
    }
  }  

  if (PCC_switch==1){
    for (BN=0; BN<My_NumGridB_AB; BN++){
      PCCDensity_Grid_B[0][BN] = 0.0;
      PCCDensity_Grid_B[1][BN] = 0.0;
    }
  }

  /* superposition of densities */

  for (ID=0; ID<grid.ranks; ID++){

    for (LN=0; LN<Num_Rcv_Grid_A2B[ID]; LN++){

      BN    = Index_Rcv_Grid_A2B[ID][3*LN+0];      
      Gc_AN = Index_Rcv_Grid_A2B[ID][3*LN+1];        
      GRc   = Index_Rcv_Grid_A2B[ID][3*LN+2]; 
      spe = WhatSpecies[Gc_AN];
      Nele  = InitN_USpin[Gc_AN] + InitN_DSpin[Gc_AN];
      Nu    = InitN_USpin[Gc_AN];
      Nd    = InitN_DSpin[Gc_AN];

      DenA0 = grid.received[ID][LN];
      if (1.0e-10<Spe_Core_Charge[spe]) DenA = DenA0*Nele/Spe_Core_Charge[spe];
      else                              DenA = 0.0;

      if (1.0e-15<Nele){
	ocupcy_u = Nu/Nele;
	ocupcy_d = Nd/Nele;
      }
      else{
	ocupcy_u = 0.0;
	ocupcy_d = 0.0;
      }

      if (density_image(GRc)){

	/* set ADensity_Grid_B */
        ADensity_Grid_B[BN] += 0.5*DenA0;

	/* spin collinear non-polarization */
	if ( SpinP_switch==0 ){
	  Density_Grid_B[0][BN] += 0.5*DenA;
	  Density_Grid_B[1][BN] += 0.5*DenA;
	}

	/* spin collinear polarization */
	else if ( SpinP_switch==1 ){
	  Density_Grid_B[0][BN] += ocupcy_u*DenA;
	  Density_Grid_B[1][BN] += ocupcy_d*DenA;
	} 

	/* spin non-collinear */
	else if ( SpinP_switch==3 ){

	  theta = Angle0_Spin[Gc_AN];
	  phi   = Angle1_Spin[Gc_AN];

	  rho = DenA;
	  mag = (ocupcy_u - ocupcy_d)*DenA;
	  magx = mag*sin(theta)*cos(phi);
	  magy = mag*sin(theta)*sin(phi);
	  magz = mag*cos(theta);

	  Density_Grid_B[0][BN] += rho;
	  Density_Grid_B[1][BN] += magx;
	  Density_Grid_B[2][BN] += magy;
	  Density_Grid_B[3][BN] += magz;
	} 

	/* partial core correction       */
	/* later add this in Set_XC_Grid */

        if (PCC_switch==1){
          double core = grid.received[ID][Num_Rcv_Grid_A2B[ID]+LN];
          if (SpinP_switch==0 || Spe_OpenCore_flag[spe]==0){
            PCCDensity_Grid_B[0][BN] += 0.5*core;
            PCCDensity_Grid_B[1][BN] += 0.5*core;
          }
          else if (Spe_OpenCore_flag[spe]==1){
            PCCDensity_Grid_B[0][BN] += core;
          }
          else if (Spe_OpenCore_flag[spe]==-1){
            PCCDensity_Grid_B[1][BN] += core;
          }
        }
      }
    }
  }
  atom_grid_free(&grid);

  /****************************************************
     initialize diagonal and off-diagonal densities
           in case of spin non-collinear DFT
  ****************************************************/

  if (SpinP_switch==3){
    for (BN=0; BN<My_NumGridB_AB; BN++){

      rho  = Density_Grid_B[0][BN];
      magx = Density_Grid_B[1][BN];
      magy = Density_Grid_B[2][BN];
      magz = Density_Grid_B[3][BN];

      Density_Grid_B[0][BN] = 0.5*(rho + magz);
      Density_Grid_B[1][BN] = 0.5*(rho - magz);
      Density_Grid_B[2][BN] = 0.5*magx;
      Density_Grid_B[3][BN] =-0.5*magy;
    }
  }

  atom_grid_distribute_density();

  /* elapsed time */
  dtime(&TEtime);
  return TEtime-TStime;
}
