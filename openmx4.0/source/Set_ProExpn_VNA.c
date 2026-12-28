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

#ifdef kcomp
static void Spherical_Bessel2( double x, int lmax, double *sb, double *dsb );
#else
static inline void Spherical_Bessel2( double x, int lmax, double *sb, double *dsb );
#endif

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
  int L,i,j,L0,Mul0,spe,size_SumNL0,size_TmpNL;
  int numprocs,myid,Num_RVNA;
  int *VNA_List;
  double kmin,kmax,Dk,Normk,tmp10;
  double ****Bessel_Pro00, ****Bessel_Pro01;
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

  double ****tables[2];
  for (int t=0; t<2; t++){
    double ****table = tables[t] = Force_Buffer(SpeciesNum,sizeof(*table),0);
    for (spe=0; spe<SpeciesNum; spe++){
      table[spe] = Force_Buffer(Spe_MaxL_Basis[spe]+1,sizeof(**table),0);
      for (L0=0; L0<=Spe_MaxL_Basis[spe]; L0++){
        int n = Spe_Num_Basis[spe][L0];
        table[spe][L0] = Force_Buffer(n,sizeof(***table),0);
        for (Mul0=0; Mul0<n; Mul0++)
          table[spe][L0][Mul0] = Force_Buffer(GL_Mesh,sizeof(double),0);
      }
    }
  }
  Bessel_Pro00 = tables[0];
  Bessel_Pro01 = tables[1];

  size_TmpNL = (List_YOUSO[25]+1)*List_YOUSO[24]*
               (2*(List_YOUSO[25]+1)+1)*Num_RVNA*(2*List_YOUSO[30]+1);
  size_SumNL0 = (List_YOUSO[25]+1)*List_YOUSO[24]*(Num_RVNA+1);

  /* PrintMemory */
  if (firsttime) {
    PrintMemory("Set_ProExpn_VNA: SumNL0",sizeof(double)*size_SumNL0,NULL);
    PrintMemory("Set_ProExpn_VNA: SumNLr0",sizeof(double)*size_SumNL0,NULL);
    PrintMemory("Set_ProExpn_VNA: TmpNL", sizeof(dcomplex)*size_TmpNL,NULL);
    PrintMemory("Set_ProExpn_VNA: TmpNLr",sizeof(dcomplex)*size_TmpNL,NULL);
    PrintMemory("Set_ProExpn_VNA: TmpNLt",sizeof(dcomplex)*size_TmpNL,NULL);
    PrintMemory("Set_ProExpn_VNA: TmpNLp",sizeof(dcomplex)*size_TmpNL,NULL);
    firsttime=0;
  }

  if (measure_time){
    time1 = 0.0;
    time2 = 0.0;
    time3 = 0.0;
    time4 = 0.0;
    time5 = 0.0;
  }

  /************************************************************
   Spe_Num_RVPS[Hwan]     ->  Num_RVNA = List_YOUSO[34]*(List_YOUSO[35]+1)
   Spe_VPS_List[Hwan][L]  ->  VNA_List[L] = 0,0,0,.., 1,1,1,.., 2,2,2,..,
   List_YOUSO[19]         ->  Num_RVNA
   List_YOUSO[30]         ->  List_YOUSO[35]
  *************************************************************/

  L = 0;
  for (i=0; i<=List_YOUSO[35]; i++){    /* max L */
    for (j=0; j<List_YOUSO[34]; j++){   /* # of radial projectors */
      VNA_List[L]  = i;
      L++;
    }
  }

  /************************************************************
   pre-calculate the time consuming part in the 'time1' part
  *************************************************************/

  kmin = Radial_kmin;
  kmax = PAO_Nkmax;
  Dk = kmax - kmin;

  for (spe=0; spe<SpeciesNum; spe++){

    for (L0=0; L0<=Spe_MaxL_Basis[spe]; L0++){
      for (Mul0=0; Mul0<Spe_Num_Basis[spe][L0]; Mul0++){

#pragma omp parallel shared(Mul0,L0,spe,Bessel_Pro01,Bessel_Pro00,GL_Weight,Dk,GL_NormK) private(i,Normk,tmp10)
	{

	  int OMPID,Nthrds,Nprocs;

	  /* get info. on OpenMP */

	  OMPID = omp_get_thread_num();
	  Nthrds = omp_get_num_threads();
	  Nprocs = omp_get_num_procs();

	  for (i=OMPID*GL_Mesh/Nthrds; i<(OMPID+1)*GL_Mesh/Nthrds; i++){

	    Normk = GL_NormK[i];
	    tmp10 = 0.50*Dk*GL_Weight[i]*Normk*Normk;

	    Bessel_Pro00[spe][L0][Mul0][i] = RF_BesselF(spe,L0,Mul0,Normk)*tmp10;
	    Bessel_Pro01[spe][L0][Mul0][i] = Bessel_Pro00[spe][L0][Mul0][i]*Normk;
	  }

#pragma omp flush(Bessel_Pro00,Bessel_Pro01)

	} /* #pragma omp parallel */

      }
    }
  }

  /************************************************************
    start the main calculation
  *************************************************************/

#pragma omp parallel shared(time_per_atom,DS_VNA,Comp2Real,Spe_VNA_Bessel,Bessel_Pro01,Bessel_Pro00,GL_NormK,List_YOUSO,VNA_List,Num_RVNA,Spe_Num_Basis,Spe_MaxL_Basis,PAO_Nkmax,atv,Gxyz,ncn,natn,Spe_Atom_Cut1,WhatSpecies,M2G,OneD2h_AN,OneD2Mc_AN,OneD_Nloop,time1,time2,time3)

  {
    int i,num0,num1;
    int L0,Mul0,L,L1,M0,M1,LL,Mul1;
    int Lmax,Lmax_Four_Int;
    double kmin,kmax,Sk,Dk;
    double tmp1,tmp2;
    double ***SumNL0;
    double ***SumNLr0;
    double *Bes00;
    double *Bes01;
    PairBessel bessel = {0};
    double stime,etime;


    /* allocation of arrays */

    PairComponents components = Projector_Components(Num_RVNA,List_YOUSO[35]);
    SumNL0 = components.radial[0];
    SumNLr0 = components.radial[1];
    SpinOrbitalBlock transforms = Pair_Transforms(1,List_YOUSO[35]);

    Bes00 = (double*)malloc(sizeof(double)*GL_Mesh);
    Bes01 = (double*)malloc(sizeof(double)*GL_Mesh);

    TwoCenterPair pair;
    ForceRange range = Force_Range(OneD_Nloop);
    while (Next_Two_Center(&range,OneD2Mc_AN,OneD2h_AN,0,&pair)){
      const int Cwan = pair.left, Hwan = pair.right;

      /****************************************************
         evaluate ovelap integrals <chi0|P> between PAOs
         and progectors of nonlocal VNA potentials.
      ****************************************************/
      /****************************************************
              \int RL(k)*RL'(k)*jl(k*R) k^2 dk^3
      ****************************************************/

      kmin = Radial_kmin;
      kmax = PAO_Nkmax;
      Sk = kmax + kmin;
      Dk = kmax - kmin;

      FOR_BASIS_SHELL(Cwan,L0,Mul0){
          for (L=0; L<Num_RVNA; L++){
            L1 = VNA_List[L];
            Clear_Pair_Shell(&components,L0,Mul0,L1,L);
	  }
      }

      Lmax = -10;
      for (L=0; L<Num_RVNA; L++){
	if (Lmax<VNA_List[L]) Lmax = VNA_List[L];
      }
      if (Spe_MaxL_Basis[Cwan]<Lmax)
	Lmax_Four_Int = 2*Lmax;
      else
        Lmax_Four_Int = 2*Spe_MaxL_Basis[Cwan];

      Pair_Bessel(&bessel,Lmax_Four_Int,pair.r,GL_Mesh,GL_NormK,0,0,Spherical_Bessel2);

      /* LL loop */

      for(LL=0; LL<=Lmax_Four_Int; LL++){

	FOR_BASIS_SHELL(Cwan,L0,Mul0){
	    for (L=0; L<Num_RVNA; L++){
	      SumNL0[L0][Mul0][L] = 0.0;
	      SumNLr0[L0][Mul0][L] = 0.0;
	    }
	}

        /* Gauss-Legendre quadrature */

        if (measure_time) dtime(&stime);

        FOR_BASIS_SHELL(Cwan,L0,Mul0){

            for (i=0; i<GL_Mesh; i++){
              Bes00[i] = Bessel_Pro00[Cwan][L0][Mul0][i]*bessel.value[LL][i];
              Bes01[i] = Bessel_Pro01[Cwan][L0][Mul0][i]*bessel.derivative[LL][i];
            }

            L = 0;
            for (L1=0; L1<=List_YOUSO[35]; L1++){
              for (Mul1=0; Mul1<List_YOUSO[34]; Mul1++){

                tmp1 = 0.0;
                tmp2 = 0.0;

                for (i=0; i<GL_Mesh; i++){
                  tmp1 += Bes00[i]*Spe_VNA_Bessel[Hwan][L1][Mul1][i];
                  tmp2 += Bes01[i]*Spe_VNA_Bessel[Hwan][L1][Mul1][i];
		}

		SumNL0[L0][Mul0][L]  = tmp1;
		SumNLr0[L0][Mul0][L] = tmp2;

                L++;
	      }
	    }
        }

        if (measure_time && range.id==0){
          dtime(&etime);
          time1 += etime - stime;
	}

	/****************************************************
         for "overlap",
	    sum_m 8*(-i)^{-L0+L1+l}*
	          C_{L0,-M0,L1,M1,l,m}*
	          \int RL(k)*RL'(k)*jl(k*R) k^2 dk^3,
	****************************************************/

        if (measure_time && range.id==0) dtime(&stime);

	Expand_Projectors(&pair,&components,LL,VNA_List,0,Num_RVNA);

        if (measure_time && range.id==0){
          dtime(&etime);
          time2 += etime - stime;
	}

      } /* LL */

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

              Transform_Shell(transforms,&components,L0,Mul0,L1,L);
	    for (M0=-L0; M0<=L0; M0++){
	      for (M1=-L1; M1<=L1; M1++){

                double value[4];
                Pair_Integral(&pair,transforms,L0+M0,L1,M1,value);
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

    Free_Pair_Bessel(&bessel);
    Free_Spin_Orbitals(transforms);

    free(Bes00);
    free(Bes01);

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

  for (int t=0; t<2; t++){
    double ****table = tables[t];
    for (spe=0; spe<SpeciesNum; spe++){
      for (L0=0; L0<=Spe_MaxL_Basis[spe]; L0++){
        for (Mul0=0; Mul0<Spe_Num_Basis[spe][L0]; Mul0++)
          free(table[spe][L0][Mul0]);
        free(table[spe][L0]);
      }
      free(table[spe]);
    }
    free(table);
  }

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
  int Mc_AN,Gc_AN,h_AN,size_TmpHNA;
  double TStime,TEtime;
  /* for OpenMP */
  int OneD_Nloop = matrix.count;
  int *OneD2Mc_AN = matrix.atoms, *OneD2h_AN = matrix.neighbors;

  dtime(&TStime);

  /****************************************************
  allocation of arrays:
  ****************************************************/

  size_TmpHNA = (List_YOUSO[25]+1)*List_YOUSO[24]*
                (2*(List_YOUSO[25]+1)+1)*
                (List_YOUSO[25]+1)*List_YOUSO[24]*
                (2*(List_YOUSO[25]+1)+1);

  /* PrintMemory */
  if (firsttime) {
    PrintMemory("Set_ProExpn_VNA: TmpHNA",sizeof(double)*size_TmpHNA,NULL);
    PrintMemory("Set_ProExpn_VNA: TmpHNAr",sizeof(double)*size_TmpHNA,NULL);
    PrintMemory("Set_ProExpn_VNA: TmpHNAt",sizeof(double)*size_TmpHNA,NULL);
    PrintMemory("Set_ProExpn_VNA: TmpHNAp",sizeof(double)*size_TmpHNA,NULL);

    firsttime=0;
  }

#pragma omp parallel shared(List_YOUSO,time_per_atom,orientation,integrals,Comp2Real,GL_Weight,Spe_ProductRF_Bessel,Spe_CrudeVNA_Bessel,GL_NormK,Spe_Num_Basis,Spe_MaxL_Basis,PAO_Nkmax,atv,Gxyz,WhatSpecies,ncn,natn,M2G,OneD2h_AN,OneD2Mc_AN,OneD_Nloop)
  {
    int L0,Mul0,L1,Mul1,M0,M1,LL;
    int Lmax_Four_Int,i,m,num0,num1;
    double Normk,kmin,kmax,Sk,Dk;
    double gant;
    double sum,sumr,sj,sjp,tmp0,tmp1,tmp10;
    PairBessel bessel = {0};

    dcomplex Ctmp2;
    dcomplex Csum,Csumr,Csumt,Csump;
    dcomplex CY,CYt,CYp;
    PairComponents components = Orbital_Components();
    SpinOrbitalBlock transforms = Pair_Transforms(1,List_YOUSO[25]+1);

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

      Pair_Bessel(&bessel,2*Spe_MaxL_Basis[basis_species],pair.r,GL_Mesh,GL_NormK,0,0,Spherical_Bessel2);

      /* loops for L0, Mul0, L1, and Mul1 */

      FOR_BASIS_SHELL(basis_species,L0,Mul0){
	  FOR_BASIS_SHELL(basis_species,L1,Mul1){

	      if (L0<=L1){
		Lmax_Four_Int = 2*L1;

		/* sum over LL */

		for(LL=0; LL<=Lmax_Four_Int; LL++){

		  if (abs(L1-LL)<=L0 && L0<=(L1+LL) ){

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

    Free_Pair_Bessel(&bessel);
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

#define xmin  0.0
#define asize_lmax 30

#ifdef kcomp
static void Spherical_Bessel2( double x, int lmax, double *sb, double *dsb )
#else
static inline void Spherical_Bessel2( double x, int lmax, double *sb, double *dsb )
#endif
{
  int m,n,nmax;
  double tsb[asize_lmax+10];
  double invx,vsb0,vsb1,vsb2,vsbi;
  double j0,j1,j0p,j1p,sf,tmp,si,co,ix,ix2;

  if (x<0.0){
    printf("minus x is invalid for Spherical_Bessel\n");
    exit(0);
  }

  /* find an appropriate nmax */

  nmax = lmax + 3*x + 20;
  if (nmax<100) nmax = 100;

  if (asize_lmax<(lmax+1)){
    printf("asize_lmax should be larger than %d in Spherical_Bessel.c\n",lmax+1);
    exit(0);
  }

  /* if x is larger than xmin */

  if ( xmin < x ){

    invx = 1.0/x;

    /* initial values */

    vsb0 = 0.0;
    vsb1 = 1.0e-14;

    /* downward recurrence from nmax-2 to lmax+2 */

    for ( n=nmax-1; (lmax+2)<n; n-- ){

      vsb2 = (2.0*n + 1.0)*invx*vsb1 - vsb0;

      if (1.0e+250<vsb2){
        tmp = 1.0/vsb2;
        vsb2 *= tmp;
        vsb1 *= tmp;
      }

      vsbi = vsb0;
      vsb0 = vsb1;
      vsb1 = vsb2;
    }

    /* downward recurrence from lmax+1 to 0 */

    n = lmax + 3;
    tsb[n-1] = vsb1;
    tsb[n  ] = vsb0;
    tsb[n+1] = vsbi;

    tmp = tsb[n-1];
    tsb[n-1] /= tmp;
    tsb[n  ] /= tmp;

    for ( n=lmax+2; 0<n; n-- ){

      tsb[n-1] = (2.0*n + 1.0)*invx*tsb[n] - tsb[n+1];

      if (1.0e+250<tsb[n-1]){
        tmp = tsb[n-1];
        for (m=n-1; m<=lmax+1; m++){
          tsb[m] /= tmp;
        }
      }
    }

    /* normalization */

    si = sin(x);
    co = cos(x);
    ix = 1.0/x;
    ix2 = ix*ix;
    j0 = si*ix;
    j1 = si*ix*ix - co*ix;

    if (fabs(tsb[1])<fabs(tsb[0])) sf = j0/tsb[0];
    else                           sf = j1/tsb[1];

    /* tsb to sb */

    for ( n=0; n<=lmax+1; n++ ){
      sb[n] = tsb[n]*sf;
    }

    /* derivative of sb */

    dsb[0] = co*ix - si*ix*ix;
    for ( n=1; n<=lmax; n++ ){
      dsb[n] = ( (double)n*sb[n-1] - (double)(n+1.0)*sb[n+1] )/(2.0*(double)n + 1.0);
    }

  }

  /* if x is smaller than xmin */

  else {

    /* sb */

    for ( n=0; n<=lmax; n++ ){
      sb[n] = 0.0;
    }
    sb[0] = 1.0;

    /* derivative of sb */

    dsb[0] = 0.0;
    for ( n=1; n<=lmax; n++ ){
      dsb[n] = ( (double)n*sb[n-1] - (double)(n+1.0)*sb[n+1] )/(2.0*(double)n + 1.0);
    }
  }
}
