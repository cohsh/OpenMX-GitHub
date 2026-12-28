/**********************************************************************
  Set_ProExpn_VNA.c:

     Set_ProExpn_VNA.c is a subroutine to calculate matrix elements and
     the derivatives of VNA projector expansion in the momentum space.

  Log of Set_ProExpn_VNA.c:

     8/Apr/2004  Released by T.Ozaki

***********************************************************************/

#define  measure_time   0

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <time.h>
#include <sys/types.h>
#include <sys/times.h>
#include <sys/time.h>
#include <sys/stat.h>
#include <unistd.h>
#include "openmx_common.h"
#include "neighbor_pairs.h"
#include "force_projector.h"
#include "mpi.h"
#include <omp.h>

static double Set_ProExpn(ProjectorMatrix matrix);
typedef enum { VNA_LOCAL_ORBITALS, VNA_NEIGHBOR_ORBITALS } VNAOrientation;
static double Set_TwoCenter_VNA(VNAOrientation orientation, ProjectorMatrix matrix,
                                double *****integrals);

double Set_ProExpn_VNA(double ****HVNA, double *****HVNA2, Type_DS_VNA *****DS_VNA)
{
  double time1,time2,time3;
  ProjectorMatrix matrix = {.source={NEUTRAL_PROJECTOR,DS_VNA,NULL,1}, .real=&HVNA};
  matrix.count = Neighbor_Pairs(&matrix.atoms,&matrix.neighbors);

  /* separable form */

  time1 = Set_ProExpn(matrix);

  /* one-center (orbitals) but two-center integrals, <Phi_{LM,L'M'}|VNA> */

  time2 = Set_TwoCenter_VNA(VNA_LOCAL_ORBITALS, matrix, HVNA2);

  /* one-center (orbitals) but two-center integrals, <VNA|Phi_{LM,L'M'}> */

  time3 = Set_TwoCenter_VNA(VNA_NEIGHBOR_ORBITALS, matrix, HVNA3);

  if (measure_time){
    printf("Time Set_ProExpn=%7.3f Set_VNA2=%7.3f Set_VNA3=%7.3f\n",time1,time2,time3);
  }

  free(matrix.atoms);
  free(matrix.neighbors);
  return time1+time2+time3;
}

static double Set_ProExpn(ProjectorMatrix matrix)
{
  Type_DS_VNA *****DS_VNA = matrix.source.neutral;
  /****************************************************
   evaluate matrix elements of neutral atom potential
   in the KB or Blochl separable form in momentum space.
  ****************************************************/
  static int firsttime=1;
  int L,i,j;
  PairBasis basis = Pair_Basis();
  int numprocs,myid,Num_RVNA;
  int *VNA_List;
  double TStime,TEtime;
  double time0,time1,time2,time3,time4,time5;
  int OneD_Nloop = matrix.count;
  int *OneD2Mc_AN = matrix.atoms, *OneD2h_AN = matrix.neighbors;

  /* MPI */
  MPI_Comm_size(mpi_comm_level1,&numprocs);
  MPI_Comm_rank(mpi_comm_level1,&myid);

  dtime(&TStime);

  /****************************************************
                 allocation of arrays:
  ****************************************************/

  Num_RVNA = List_YOUSO[34]*(List_YOUSO[35] + 1);

  VNA_List = Force_Buffer(Num_RVNA,sizeof(*VNA_List),0);

  if (firsttime) {
    Report_Projector_Workspace("Set_ProExpn_VNA",basis,Num_RVNA,List_YOUSO[35]);
    firsttime=0;
  }

  if (measure_time){
    time1 = 0.0;
    time2 = 0.0;
    time3 = 0.0;
    time4 = 0.0;
    time5 = 0.0;
  }

  PairOrbitals orbitals = Tabulate_Orbitals(basis,PAIR_NEUTRAL);
  const double **rows = Force_Buffer((size_t)SpeciesNum*Num_RVNA,sizeof(*rows),0);
  L = 0;
  for (i=0; i<=List_YOUSO[35]; i++){
    for (j=0; j<List_YOUSO[34]; j++){
      VNA_List[L] = i;
      for (int s=0; s<SpeciesNum; s++)
        rows[(size_t)s*Num_RVNA+L] = Spe_VNA_Bessel[s][i][j];
      L++;
    }
  }

#pragma omp parallel
  {
    int num0,num1,L0,Mul0,L,L1,M0,M1;
    BesselTable bessel = {0};
    double stime,etime;
    PairComponents components = Projector_Components(&orbitals,Num_RVNA,List_YOUSO[35]);
    TwoCenterPair pair;
    ForceRange range = Force_Range(OneD_Nloop);
    while (Next_Two_Center(&range,OneD2Mc_AN,OneD2h_AN,0,&pair)){
      const int Cwan = pair.left, Hwan = pair.right;
      Clear_Projectors(&pair,&components,VNA_List,0,Num_RVNA);
      int limit = Pair_Bessel(&bessel,&pair,List_YOUSO[35],&orbitals);
      for (int l=0; l<=limit; l++){
        if (measure_time && range.id==0) dtime(&stime);
        Project_Radial(&pair,&components,&orbitals,&bessel,l,VNA_List,0,Num_RVNA,
                       rows ? rows+(size_t)Hwan*Num_RVNA : NULL);
        if (measure_time && range.id==0){
          dtime(&etime);
          time1 += etime-stime;
          dtime(&stime);
        }
        Expand_Projectors(&pair,&components,l,VNA_List,0,Num_RVNA);
        if (measure_time && range.id==0){
          dtime(&etime);
          time2 += etime-stime;
        }
      }

      /****************************************************
                        Complex to Real
      ****************************************************/

      if (measure_time) dtime(&stime);

      num0 = 0;
      for (L0=0; L0<=Spe_MaxL_Basis[Cwan]; L0++){
	for (Mul0=0; Mul0<Spe_Num_Basis[Cwan][L0]; Mul0++){

	  num1 = 0;
	  for (L=0; L<Num_RVNA; L++){
	    L1 = VNA_List[L];

              Transform_Shell(components.transforms,&components,L0,Mul0,L1,L);
	    for (M0=-L0; M0<=L0; M0++){
	      for (M1=-L1; M1<=L1; M1++){

                double value[4];
                Pair_Integral(&pair,components.transforms,L0+M0,L1,M1,value);
                for (int d=0; d<4; d++)
                  DS_VNA[d][pair.atom][pair.h][num0+L0+M0][num1+L1+M1] =
                    (d==0 ? 8.0 : -8.0)*(Type_DS_VNA)value[d];

	      }
	    }

	    num1 = num1 + 2*L1 + 1;
	  }

	  num0 = num0 + 2*L0 + 1;
	} /* M0 */
      } /* L0 */

      if (measure_time && range.id==0){
	dtime(&etime);
	time3 += etime - stime;
      }

      Finish_Pair_Time(pair.global,pair.start);

    } /* Mc_AN */

    /* freeing of arrays */

    Free_Bessel_Table(&bessel);


    Free_Pair_Components(&components);

#pragma omp flush(DS_VNA)

  } /* #pragma omp parallel */

  Assemble_Projector_Matrix(matrix,myid,numprocs,
                            measure_time ? &time4 : NULL,measure_time ? &time5 : NULL);

  if (measure_time){
    printf("Set_ProExpn_VNA myid=%2d time1=%7.3f time2=%7.3f time3=%7.3f time4=%7.3f time5=%7.3f\n",
            myid,time1,time2,time3,time4,time5);fflush(stdout);
  }

  /****************************************************
                   freeing of arrays:
  ****************************************************/

  free(VNA_List);
  free(rows);
  free(orbitals.samples);

  /* for time */
  dtime(&TEtime);
  time0 = TEtime - TStime;

  return time0;
}

/* Both orbitals lie on the same atom. The potential may be on either
   end of the directed pair, so the orbital species determines the block size. */
static double Set_TwoCenter_VNA(VNAOrientation orientation, ProjectorMatrix matrix,
                                double *****integrals)
{
  static int firsttime=1;
  int Mc_AN,Gc_AN,h_AN;
  PairBasis basis = Pair_Basis();
  double TStime,TEtime;
  /* for OpenMP */
  int OneD_Nloop = matrix.count;
  int *OneD2Mc_AN = matrix.atoms, *OneD2h_AN = matrix.neighbors;

  dtime(&TStime);

  /****************************************************
  allocation of arrays:
  ****************************************************/

  if (firsttime) {
    size_t bytes = sizeof(dcomplex)*Pair_Orbital_Size(basis);
    PrintMemory("Set_ProExpn_VNA: TmpHNA",bytes,NULL);
    PrintMemory("Set_ProExpn_VNA: TmpHNAr",bytes,NULL);
    PrintMemory("Set_ProExpn_VNA: TmpHNAt",bytes,NULL);
    PrintMemory("Set_ProExpn_VNA: TmpHNAp",bytes,NULL);

    firsttime=0;
  }

#pragma omp parallel shared(List_YOUSO,time_per_atom,orientation,integrals,Comp2Real,GL_Weight,Spe_ProductRF_Bessel,Spe_CrudeVNA_Bessel,GL_NormK,Spe_Num_Basis,Spe_MaxL_Basis,PAO_Nkmax,atv,Gxyz,WhatSpecies,ncn,natn,M2G,OneD2h_AN,OneD2Mc_AN,OneD_Nloop)
  {
    int L0,Mul0,L1,Mul1,M0,M1,LL;
    int Lmax_Four_Int,i,m,num0,num1;
    double Normk,kmin,kmax,Sk,Dk;
    double gant;
    double sum,sumr,sj,sjp,tmp0,tmp1,tmp10;
    BesselTable bessel = {0};

    dcomplex Ctmp2;
    dcomplex Csum,Csumr,Csumt,Csump;
    dcomplex CY,CYt,CYp;
    PairComponents components = Orbital_Components(basis);
    SpinOrbitalBlock transforms = Pair_Transforms(1,basis.width,basis.width);

    TwoCenterPair pair;
    ForceRange range = Force_Range(OneD_Nloop);
    while (Next_Two_Center(&range,OneD2Mc_AN,OneD2h_AN,orientation==VNA_NEIGHBOR_ORBITALS,&pair)){
      const int basis_species = pair.left, potential_species = pair.right;

      /****************************************************
         evaluate overlap integrals <Phi_{LM,L'M'}|VNA>
         between VNA and PAO.
      ****************************************************/
      /****************************************************
       \int VNA(k)*Spe_ProductRF_Bessel(k)*jl(k*R) k^2 dk^3
      ****************************************************/

      kmin = Radial_kmin;
      kmax = PAO_Nkmax;
      Sk = kmax + kmin;
      Dk = kmax - kmin;

      FOR_BASIS_SHELL(basis_species,L0,Mul0){
	  FOR_BASIS_SHELL(basis_species,L1,Mul1){
	      Clear_Pair_Shell(&components,L0,Mul0,L1,Mul1);
	  }
      }

      Tabulate_Bessel(&bessel,2*Spe_MaxL_Basis[basis_species],pair.r,GL_Mesh,GL_NormK,0,0,NULL);

      /* loops for L0, Mul0, L1, and Mul1 */

      FOR_BASIS_SHELL(basis_species,L0,Mul0){
	  FOR_BASIS_SHELL(basis_species,L1,Mul1){

	      if (L0<=L1){
		Lmax_Four_Int = 2*L1;

		/* sum over LL */

		for(LL=0; LL<=Lmax_Four_Int; LL++){

		  if (Pair_Couples(L0,L1,LL)){

		    sum  = 0.0;
		    sumr = 0.0;

		    /* Gauss-Legendre quadrature */

		    for (i=0; i<GL_Mesh; i++){

		      Normk = GL_NormK[i];

		      sj  =  bessel.value[LL][i];
		      sjp = bessel.derivative[LL][i];

		      tmp0 = Spe_CrudeVNA_Bessel[potential_species][i];
		      tmp1 = Spe_ProductRF_Bessel[basis_species][L0][Mul0][L1][Mul1][LL][i];
		      tmp10 = 0.50*Dk*tmp0*tmp1*GL_Weight[i]*Normk*Normk;

		      sum  += tmp10*sj;
		      sumr += tmp10*sjp*Normk;
		    }

		    /* sum over m */

		    for (M0=-L0; M0<=L0; M0++){
		      for (M1=-L1; M1<=L1; M1++){

			Csum = Complex(0.0,0.0);
			Csumr = Complex(0.0,0.0);
			Csumt = Complex(0.0,0.0);
			Csump = Complex(0.0,0.0);

			for(m=-LL; m<=LL; m++){

			  if ( (M1-m)==M0){

			    Pair_Harmonics(&pair,LL,m,0,&CY,&CYt,&CYp);

			    gant = pow(-1.0,(double)abs(m))*Gaunt(L0,M0,L1,M1,LL,-m);

			    /* S */

			    Ctmp2 = CRmul(CY,gant);
			    Csum = Cadd(Csum,Ctmp2);

			    /* dS/dt */

			    Ctmp2 = CRmul(CYt,gant);
			    Csumt = Cadd(Csumt,Ctmp2);

			    /* dS/dp */

			    Ctmp2 = CRmul(CYp,gant);
			    Csump = Cadd(Csump,Ctmp2);
			  }

			}

			/* S */
			Add_Pair_Components(&components,L0,Mul0,L0+M0,L1,Mul1,L1+M1,
                                            sum,sumr,Csum,Csumt,Csump);
		      }
		    }
		  }
		} /* LL */
	      } /* if (L0<=L1) */
	  }
      }

      /* copy the upper part to the lower part */

      FOR_BASIS_SHELL(basis_species,L0,Mul0){
	  FOR_BASIS_SHELL(basis_species,L1,Mul1){
	      if (L0<=L1){
		for (M0=-L0; M0<=L0; M0++){
		  for (M1=-L1; M1<=L1; M1++){

		    for (int d=0; d<4; d++)
                      components.orbitals[d][L1][Mul1][L1+M1][L0][Mul0][L0+M0] =
                        Conjg(components.orbitals[d][L0][Mul0][L0+M0][L1][Mul1][L1+M1]);

		  }
		}
	      }
	  }
      }

      /****************************************************
                         Complex to Real
      ****************************************************/

      num0 = 0;
      FOR_BASIS_SHELL(basis_species,L0,Mul0){

	  num1 = 0;
	  FOR_BASIS_SHELL(basis_species,L1,Mul1){

              Write_Pair_Shell(&pair,transforms,&components,L0,Mul0,L1,Mul1,
                               num0,num1,integrals);
              num1 = num1 + 2*L1 + 1;
	  }

	  num0 = num0 + 2*L0 + 1;
      }

      Finish_Pair_Time(pair.global,pair.start);

    } /* Mc_AN */

    /* freeing of arrays */

    Free_Pair_Components(&components);

    Free_Bessel_Table(&bessel);
    Free_Spin_Orbitals(transforms);

#pragma omp flush(integrals)

  } /* #pragma omp parallel */

  /* The local-orbital pass supplies the on-site Hamiltonian. */
  if (orientation==VNA_LOCAL_ORBITALS){
    double ****HVNA = matrix.real[0];
    for (Mc_AN=1; Mc_AN<=Matomnum; Mc_AN++){
      Gc_AN = M2G[Mc_AN];
      int count = Spe_Total_NO[WhatSpecies[Gc_AN]];
      for (int i=0; i<count; i++){
        for (int j=0; j<count; j++) HVNA[Mc_AN][0][i][j] = 0.0;
      }
      for (h_AN=0; h_AN<=FNAN[Gc_AN]; h_AN++){
        for (int i=0; i<count; i++){
          for (int j=0; j<count; j++){
            HVNA[Mc_AN][0][i][j] += integrals[0][Mc_AN][h_AN][i][j];
          }
        }
      }
    }
  }

  dtime(&TEtime);
  return TEtime - TStime;
}
