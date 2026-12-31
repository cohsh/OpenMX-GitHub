/**********************************************************************
  Voronoi_Orbital_Moment.c:

   Voronoi_Orbital_Moment.c is a subroutine to calculate orbital 
   magnetic moment at each atomic site b a Voronoi decomposition 
   method

  Log of Voronoi_Orbital_Moment.c:

    23/Nov./2006  Released by T.Ozaki

***********************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include "openmx_common.h"
#include "mpi.h"
#include "atom_grid.h"
#include "basis_functions.h"
#include "force_density.h"
#include "orbital_integrals.h"
#include "pair_blocks.h"


/* angular momenta and radial functions of the projection on each atom */

enum { Lmax = 3, Radials = 4, Functions = (Lmax+1)*(Lmax+1)*Radials };

static void Orbitals_on_Grid(int wan, const double point[3], double *chi);

static void Generate_L_Matrix(double matrix[3][Lmax+1][2*Lmax+1][2*Lmax+1]);


void Voronoi_Orbital_Moment()
{
  int myid;
  MPI_Comm_rank(mpi_comm_level1,&myid);

  if (myid==Host_ID) printf("\n<Voronoi_Orbital_Moment>  calculate Voronoi orbital moment\n");fflush(stdout);

  const size_t block = (size_t)Functions*List_YOUSO[7];
  double *table = Force_Buffer(Max_GridN_Atom,Functions*sizeof(*table),0);
  double *row = Force_Buffer(List_YOUSO[7],sizeof(*row),0);

  /* imaginary part of the density matrix of all atoms */

  double ****iDM0[2] = {gather_pair_blocks(iDM[0][0]),gather_pair_blocks(iDM[0][1])};

  double angular[3][Lmax+1][2*Lmax+1][2*Lmax+1];
  Generate_L_Matrix(angular);

  /*****************************************************
      calculate the Voronoi orbital magnetic moment
  *****************************************************/

  for (int Mc_AN=1; Mc_AN<=Matomnum; Mc_AN++){

    const int Gc_AN = M2G[Mc_AN];

    /* basis functions on atom Mc_AN with the weight of its Voronoi cell */

#pragma omp parallel for
    for (int Nc=0; Nc<GridN_Atom[Gc_AN]; Nc++){
      double point[3],*chi = table+(size_t)Functions*Nc;
      atom_grid_displacement(Mc_AN,Nc,point);
      const double FuzzyW = Fuzzy_Weight(Gc_AN,Mc_AN,0,point[0]+Gxyz[Gc_AN][1],
                                         point[1]+Gxyz[Gc_AN][2],point[2]+Gxyz[Gc_AN][3]);
      Orbitals_on_Grid(WhatSpecies[Gc_AN],point,chi);
      for (int f=0; f<Functions; f++) chi[f] *= FuzzyW;
    }

    /* weighted overlap matrix with the orbitals of each neighbor */

    double *WOLP = Force_Buffer(FNAN[Gc_AN]+1,block*sizeof(*WOLP),0);
#pragma omp parallel for schedule(dynamic)
    for (int h=0; h<=FNAN[Gc_AN]; h++)
      integrate_neighbor(myid,Mc_AN,h,Functions,table,WOLP+h*block);

    double moment[3] = {0.0,0.0,0.0};

    for (int pair=0; pair<(FNAN[Gc_AN]+1)*(FNAN[Gc_AN]+1); pair++){

      const int hL_AN = pair/(FNAN[Gc_AN]+1), hR_AN = pair%(FNAN[Gc_AN]+1);
      const int kl = RMI1[Mc_AN][hL_AN][hR_AN];
      if (kl<0) continue;

      const int left = natn[Gc_AN][hL_AN];
      const int rows = Spe_Total_CNO[WhatSpecies[left]];
      const int cols = Spe_Total_CNO[WhatSpecies[natn[Gc_AN][hR_AN]]];

      for (int f=0; f<Functions; f++){

        /* f = (L*L+ML)*Radials+p, couples to all MR of the same L and p */

        const int k = f/Radials, p = f%Radials;
        const int L = (int)sqrt((double)k);

        for (int n=0; n<cols; n++) row[n] = 0.0;
        for (int m=0; m<rows; m++){
          const double weight = WOLP[hL_AN*block+(size_t)f*rows+m];
          for (int n=0; n<cols; n++)
            row[n] += weight*(iDM0[0][left][kl][m][n]+iDM0[1][left][kl][m][n]);
        }

        for (int MR=0; MR<=2*L; MR++){
          const double *right = WOLP+hR_AN*block+(size_t)((L*L+MR)*Radials+p)*cols;
          double sum = 0.0;
          for (int n=0; n<cols; n++) sum += row[n]*right[n];
          for (int d=0; d<3; d++) moment[d] -= sum*angular[d][L][k-L*L][MR];
        }
      }
    }

    free(WOLP);

    const double lx = moment[0],ly = moment[1],lz = moment[2];
    const double MagL = sqrt(lx*lx + ly*ly + lz*lz);

    printf("Gc_AN=%2d |L|=%15.12f lx=%15.12f ly=%15.12f lz=%15.12f\n",Gc_AN,MagL,lx,ly,lz); 

  } /* Mc_AN */

  free(row);
  free(table);
  for (int k=0; k<2; k++) free(iDM0[k]);
}


/* Put function p of component M of angular momentum L at (L*L+M)*Radials+p. The
   harmonics beyond the table take its radial functions of the largest L. */
static void Orbitals_on_Grid(int wan, const double point[3], double *chi)
{
  const double R = sqrt(point[0]*point[0]+point[1]*point[1]+point[2]*point[2]);
  double harmonics[(Lmax+1)*(Lmax+1)];
  real_harmonics(Lmax,point,harmonics);

  for (int L0=0; L0<=Lmax; L0++){
    const int L = L0<=Spe_PAO_LMAX[wan] ? L0 : Spe_PAO_LMAX[wan];
    for (int Mul0=0; Mul0<Radials; Mul0++){
      const double radial = Mul0<Spe_PAO_Mul[wan] ? RadialF(wan,L,Mul0,R) : 0.0;
      for (int k=L0*L0; k<(L0+1)*(L0+1); k++) chi[k*Radials+Mul0] = radial*harmonics[k];
    }
  }
}


/* Components of the angular momentum between the real harmonics of each L. The
   matrices are purely imaginary, and their imaginary parts are returned. */
static void Generate_L_Matrix(double matrix[3][Lmax+1][2*Lmax+1][2*Lmax+1])
{
  for (int L=0; L<=Lmax; L++){
    for (int M1=0; M1<=2*L; M1++){
      for (int M2=0; M2<=2*L; M2++){

        double sum[3] = {0.0,0.0,0.0};

        for (int M3=0; M3<=2*L; M3++){
          const dcomplex left = Comp2Real[L][M1][M3];
          const int m = M3-L;

          for (int step=-1; step<=1; step++){
            if (m+step<-L || L<m+step) continue;

            const dcomplex right = Comp2Real[L][M2][M3+step];
            const double re = left.r*right.r+left.i*right.i;
            const double im = left.r*right.i-left.i*right.r;

            if (step==0) sum[2] += m*im;
            else{
              const double ladder = 0.5*sqrt((double)(L*(L+1)-m*(m+step)));
              sum[0] += ladder*im;
              sum[1] += step*ladder*re;
            }
          }
        }

        for (int d=0; d<3; d++) matrix[d][L][M1][M2] = sum[d];
      }
    }
  }
}
