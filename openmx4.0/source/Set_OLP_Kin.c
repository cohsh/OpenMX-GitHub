/**********************************************************************
  Set_OLP_Kin.c:

     Set_OLP_Kin.c is a subroutine to calculate the overlap matrix
     and the matrix for the kinetic operator in momentum space.

  Log of Set_OLP_Kin.c:

     15/Oct./2002  Released by T.Ozaki
     25/Nov./2014  Memory allocation modified by A.M. Ito (AITUNE)

***********************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include "openmx_common.h"
#include "mpi.h"
#include <omp.h>
#include "neighbor_pairs.h"

#ifdef kcomp
dcomplex****** Allocate6D_dcomplex(int size_1, int size_2, int size_3,
                                          int size_4, int size_5, int size_6);
double**** Allocate4D_double(int size_1, int size_2, int size_3, int size_4);
void Free6D_dcomplex(dcomplex****** buffer);
void Free4D_double(double**** buffer);
#else
static inline dcomplex****** Allocate6D_dcomplex(int size_1, int size_2, int size_3,
                                                 int size_4, int size_5, int size_6);
static inline double**** Allocate4D_double(int size_1, int size_2, int size_3, int size_4);
void Free6D_dcomplex(dcomplex****** buffer);
void Free4D_double(double**** buffer);
#endif

/* Interpolate each selected orbital once per mesh. On the two projector
   grids store the integration weight and its extra k factor for d/dr. */
PairOrbitals Tabulate_Orbitals(PairBasis basis, PairMesh mesh)
{
  int n = mesh==PAIR_NEUTRAL ? GL_Mesh : OneD_Grid+1;
  double span = PAO_Nkmax-Radial_kmin;
  PairOrbitals t = {basis,n,mesh==PAIR_OVERLAP ? n : 2*n,
                    mesh==PAIR_NEUTRAL ? 0.0 : span/OneD_Grid,
                    NULL,mesh==PAIR_NEUTRAL ? GL_NormK : NULL};
  size_t shells = (size_t)SpeciesNum*basis.channels*basis.radial;
  t.samples = Force_Buffer(shells,t.stride*sizeof(double),0);
#pragma omp parallel for schedule(static)
  for (int s=0; s<SpeciesNum; s++){
    int l, radial;
    FOR_BASIS_SHELL(s,l,radial){
      double *row = Orbital_Row(&t,s,l,radial);
      for (int i=0; i<n; i++){
        double k = Pair_Momentum(&t,i);
        double f = RF_BesselF(s,l,radial,k);
        if (mesh==PAIR_OVERLAP) row[i] = f;
        else{
          double weight = mesh==PAIR_NEUTRAL ? 0.5*span*GL_Weight[i]
                                             : Trapezoid_Weight(i)*t.step;
          row[i] = weight*k*k*f;
          row[n+i] = row[i]*k;
        }
      }
    }
  }
  return t;
}

double Set_OLP_Kin(double *****OLP, double *****H0)
{
  /****************************************************
          Evaluate overlap and kinetic integrals
                 in the momentum space
  ****************************************************/
  static int firsttime=1;
  PairBasis basis = Pair_Basis();
  double time0;
  double TStime,TEtime;
  int numprocs,myid;
  int OneD_Nloop;
  int *OneD2Mc_AN,*OneD2h_AN;

  /* MPI */
  MPI_Comm_size(mpi_comm_level1,&numprocs);
  MPI_Comm_rank(mpi_comm_level1,&myid);

  dtime(&TStime);

  /****************************************************
   MPI_Barrier
  ****************************************************/

  MPI_Barrier(mpi_comm_level1);

  /* PrintMemory */

  if (firsttime) {

    size_t shells = (size_t)basis.channels*basis.radial;
    size_t size_SumS0 = shells*shells;
    size_t size_TmpOLP = Pair_Orbital_Size(basis);

    PrintMemory("Set_OLP_Kin: SumS0",  sizeof(double)*size_SumS0,NULL);
    PrintMemory("Set_OLP_Kin: SumK0",  sizeof(double)*size_SumS0,NULL);
    PrintMemory("Set_OLP_Kin: SumSr0", sizeof(double)*size_SumS0,NULL);
    PrintMemory("Set_OLP_Kin: SumKr0", sizeof(double)*size_SumS0,NULL);
    PrintMemory("Set_OLP_Kin: TmpOLP", sizeof(dcomplex)*size_TmpOLP,NULL);
    PrintMemory("Set_OLP_Kin: TmpOLPr",sizeof(dcomplex)*size_TmpOLP,NULL);
    PrintMemory("Set_OLP_Kin: TmpOLPt",sizeof(dcomplex)*size_TmpOLP,NULL);
    PrintMemory("Set_OLP_Kin: TmpOLPp",sizeof(dcomplex)*size_TmpOLP,NULL);
    PrintMemory("Set_OLP_Kin: TmpKin", sizeof(dcomplex)*size_TmpOLP,NULL);
    PrintMemory("Set_OLP_Kin: TmpKinr",sizeof(dcomplex)*size_TmpOLP,NULL);
    PrintMemory("Set_OLP_Kin: TmpKint",sizeof(dcomplex)*size_TmpOLP,NULL);
    PrintMemory("Set_OLP_Kin: TmpKinp",sizeof(dcomplex)*size_TmpOLP,NULL);
    firsttime=0;
  }

  /* one-dimensionalize the Mc_AN and h_AN loops */

  OneD_Nloop = Neighbor_Pairs(&OneD2Mc_AN, &OneD2h_AN);

  PairOrbitals orbitals = Tabulate_Orbitals(basis,PAIR_OVERLAP);

#pragma omp parallel
  {

    int L0,Mul0,L1,Mul1,M0,M1;
    int Lmax_Four_Int;
    int i,j,k,l,m,p;
    int num0,num1;

    double h = orbitals.step;
    double Bessel_Pro0,Bessel_Pro1;
    double tmp0,tmp1,tmp2,tmp3,tmp4;
    double coe0,coe1;
    double Normk,Normk2;
    BesselTable bessel = {0};
    enum { overlap, kinetic_energy, overlap_dr, kinetic_dr, terms_count };
    double ****sums[terms_count];
    dcomplex CsumS_Lx,CsumS_Ly,CsumS_Lz;
    dcomplex Ctmp1,Ctmp2;
    dcomplex CY,CYt,CYp;
    PairComponents components = Orbital_Components(basis);
    PairComponents kinetic = Orbital_Components(basis);

    for (int t=0; t<terms_count; t++)
      sums[t] = Allocate4D_double(basis.channels, basis.radial, basis.channels, basis.radial);

    SpinOrbitalBlock transforms = Pair_Transforms(2,basis.width,basis.width);
    TwoCenterPair pair;
    ForceRange range = Force_Range(OneD_Nloop);
    while (Next_Two_Center(&range,OneD2Mc_AN,OneD2h_AN,0,&pair)){
      const int Cwan = pair.left, Hwan = pair.right;

      /****************************************************
          Overlap and the derivative
              \int RL(k)*RL'(k)*jl(k*R) k^2 dk^3,
              \int RL(k)*RL'(k)*j'l(k*R) k^3 dk^3

          Kinetic
              \int RL(k)*RL'(k)*jl(k*R) k^4 dk^3,
              \int RL(k)*RL'(k)*j'l(k*R) k^5 dk^3
      ****************************************************/

      FOR_BASIS_SHELL(Cwan,L0,Mul0){
	  FOR_BASIS_SHELL(Hwan,L1,Mul1){
	      Clear_Pair_Shell(&components,L0,Mul0,L1,Mul1);
              Clear_Pair_Shell(&kinetic,L0,Mul0,L1,Mul1);
	  }
      }

      Lmax_Four_Int = Pair_Bessel(&bessel,&pair,Spe_MaxL_Basis[Hwan],&orbitals);

      /* l loop */

      for(l=0; l<=Lmax_Four_Int; l++){

        FOR_BASIS_SHELL(Cwan,L0,Mul0){
            FOR_BASIS_SHELL(Hwan,L1,Mul1){
                for (int t=0; t<terms_count; t++) sums[t][L0][Mul0][L1][Mul1] = 0.0;
            }
        }

	for (i=0; i<=OneD_Grid; i++){

          coe0 = Trapezoid_Weight(i);

	  Normk = Pair_Momentum(&orbitals,i);
          Normk2 = Normk*Normk;

	  FOR_BASIS_SHELL(Cwan,L0,Mul0){

	      Bessel_Pro0 = Orbital_Row(&orbitals,Cwan,L0,Mul0)[i];

              tmp0 = coe0*h*Normk2*Bessel_Pro0;
              tmp1 = tmp0*bessel.value[l][i];
              tmp2 = tmp0*Normk*bessel.derivative[l][i];

	      FOR_BASIS_SHELL(Hwan,L1,Mul1){

                  Bessel_Pro1 = Orbital_Row(&orbitals,Hwan,L1,Mul1)[i];

                  tmp3 = tmp1*Bessel_Pro1;
                  tmp4 = tmp2*Bessel_Pro1;

                  sums[overlap][L0][Mul0][L1][Mul1] += tmp3;
                  sums[kinetic_energy][L0][Mul0][L1][Mul1] += tmp3*Normk2;

                  sums[overlap_dr][L0][Mul0][L1][Mul1] += tmp4;
                  sums[kinetic_dr][L0][Mul0][L1][Mul1] += tmp4*Normk2;
	      }
	  }
	}

        /****************************************************
          For overlap and the derivative,
          sum_m 8*(-i)^{-L0+L1+1}*
                C_{L0,-M0,L1,M1,l,m}*Y_{lm}
                \int RL(k)*RL'(k)*jl(k*R) k^2 dk^3,

          For kinetic,
          sum_m 4*(-i)^{-L0+L1+1}*
                C_{L0,-M0,L1,M1,l,m}*
                \int RL(k)*RL'(k)*jl(k*R) k^4 dk^3,
        ****************************************************/

        m = -l-1;
          while (Next_Conjugate_Harmonic(&pair,l,&m,&CY,&CYt,&CYp)){

          FOR_BASIS_SHELL(Cwan,L0,Mul0){
              FOR_BASIS_SHELL(Hwan,L1,Mul1){

                PairExpansion terms[] = {
                  {&components,sums[overlap][L0][Mul0][L1][Mul1],sums[overlap_dr][L0][Mul0][L1][Mul1]},
                  {&kinetic,sums[kinetic_energy][L0][Mul0][L1][Mul1],sums[kinetic_dr][L0][Mul0][L1][Mul1]}
                };
                Expand_Pair(L0,Mul0,L1,Mul1,l,m,CY,CYt,CYp,terms,2);
              }
          }
        }
      } /* l */

      /****************************************************
                         Complex to Real
      ****************************************************/

      num0 = 0;
      FOR_BASIS_SHELL(Cwan,L0,Mul0){

          num1 = 0;
          FOR_BASIS_SHELL(Hwan,L1,Mul1){

              Transform_Shell(transforms,&components,L0,Mul0,L1,Mul1);
              Transform_Shell(transforms+4,&kinetic,L0,Mul0,L1,Mul1);
              for (M0=-L0; M0<=L0; M0++){
		for (M1=-L1; M1<=L1; M1++){

                  CsumS_Lx = Complex(0.0,0.0);
                  CsumS_Ly = Complex(0.0,0.0);
                  CsumS_Lz = Complex(0.0,0.0);

                  for (k=-L1; k<=L1; k++){

                    /*** S_Lx ***/

                    /*  Y k+1 */
                    if (k<L1){
                      coe0 = sqrt((double)((L1-k)*(L1+k+1)));
                      Ctmp1 = Cmul(transforms[0][L0+M0][L1+k+1],Comp2Real[L1][L1+M1][L1+k]);
                      Ctmp1.r = 0.5*coe0*Ctmp1.r;
                      Ctmp1.i = 0.5*coe0*Ctmp1.i;
                      CsumS_Lx = Cadd(CsumS_Lx,Ctmp1);
		    }

                    /*  Y k-1 */
                    if (-L1<k){
                      coe1 = sqrt((double)((L1+k)*(L1-k+1)));
                      Ctmp1 = Cmul(transforms[0][L0+M0][L1+k-1],Comp2Real[L1][L1+M1][L1+k]);
                      Ctmp1.r = 0.5*coe1*Ctmp1.r;
                      Ctmp1.i = 0.5*coe1*Ctmp1.i;
                      CsumS_Lx = Cadd(CsumS_Lx,Ctmp1);
		    }

                    /*** S_Ly ***/

                    /*  Y k+1 */

                    if (k<L1){
                      Ctmp1 = Cmul(transforms[0][L0+M0][L1+k+1],Comp2Real[L1][L1+M1][L1+k]);
                      Ctmp2.r = 0.5*coe0*Ctmp1.i;
                      Ctmp2.i =-0.5*coe0*Ctmp1.r;
                      CsumS_Ly = Cadd(CsumS_Ly,Ctmp2);
		    }

                    /*  Y k-1 */

                    if (-L1<k){
                      Ctmp1 = Cmul(transforms[0][L0+M0][L1+k-1],Comp2Real[L1][L1+M1][L1+k]);
                      Ctmp2.r =-0.5*coe1*Ctmp1.i;
                      Ctmp2.i = 0.5*coe1*Ctmp1.r;
                      CsumS_Ly = Cadd(CsumS_Ly,Ctmp2);
		    }

                    /*** S_Lz ***/

                    Ctmp1    = Cmul(transforms[0][L0+M0][L1+k],Comp2Real[L1][L1+M1][L1+k]);
                    Ctmp1.r = (double)k*Ctmp1.r;;
                    Ctmp1.i = (double)k*Ctmp1.i;
                    CsumS_Lz = Cadd(CsumS_Lz,Ctmp1);
                  }

                  OLP_L[0][pair.atom][pair.h][num0+L0+M0][num1+L1+M1] = 8.0*CsumS_Lx.i;
                  OLP_L[1][pair.atom][pair.h][num0+L0+M0][num1+L1+M1] = 8.0*CsumS_Ly.i;
                  OLP_L[2][pair.atom][pair.h][num0+L0+M0][num1+L1+M1] = 8.0*CsumS_Lz.i;

                  int row = num0+L0+M0, col = num1+L1+M1;
                  Write_Pair_Integral(&pair,transforms,L0+M0,L1,M1,row,col,OLP,8.0);
                  Write_Pair_Integral(&pair,transforms+4,L0+M0,L1,M1,row,col,H0,4.0);
                  /* Retain the eigenvalue stabilization term. */
                  OLP[0][pair.atom][pair.h][row][col] += rnd(1.0e-13);

		}
	      }

              num1 = num1 + 2*L1 + 1;
          }

          num0 = num0 + 2*L0 + 1;
      }

      Finish_Pair_Time(pair.global,pair.start);
    } /* end of loop for Nloop */

    /* freeing of arrays */
    Free_Bessel_Table(&bessel);
    Free_Spin_Orbitals(transforms);
    Free_Pair_Components(&components);
    Free_Pair_Components(&kinetic);
    for (int t=0; t<terms_count; t++) Free4D_double(sums[t]);
  } /* #pragma omp parallel */

  /****************************************************
                   freeing of arrays:
  ****************************************************/

  free(orbitals.samples);
  free(OneD2h_AN);
  free(OneD2Mc_AN);

  /* for time */
  dtime(&TEtime);
  time0 = TEtime - TStime;

  return time0;
}

#ifdef kcomp
dcomplex****** Allocate6D_dcomplex(int size_1, int size_2, int size_3, int size_4, int size_5, int size_6)
#else
static inline dcomplex****** Allocate6D_dcomplex(int size_1, int size_2, int size_3, int size_4, int size_5, int size_6)
#endif
{
  int i, j, k, l, m;

  dcomplex****** buffer = (dcomplex******)malloc(sizeof(dcomplex*****)*size_1);
  buffer[0] = (dcomplex*****)malloc(sizeof(dcomplex****)*size_1*size_2);
  buffer[0][0] = (dcomplex****)malloc(sizeof(dcomplex***)*size_1*size_2*size_3);
  buffer[0][0][0] = (dcomplex***)malloc(sizeof(dcomplex**)*size_1*size_2*size_3*size_4);
  buffer[0][0][0][0] = (dcomplex**)malloc(sizeof(dcomplex*)*size_1*size_2*size_3*size_4*size_5);
  buffer[0][0][0][0][0] = (dcomplex*)malloc(sizeof(dcomplex)*size_1*size_2*size_3*size_4*size_5*size_6);

  for (i=0; i<size_1; i++){
    buffer[i] = buffer[0] + i * size_2;
    for (j=0; j<size_2; j++){
      buffer[i][j] = buffer[0][0] + (i * size_2 + j) * size_3;
      for (k=0; k<size_3; k++){
	buffer[i][j][k] = buffer[0][0][0] + ((i * size_2 + j) * size_3 + k) * size_4;
	for (l=0; l<size_4; l++){
	  buffer[i][j][k][l] = buffer[0][0][0][0] + (((i * size_2 + j) * size_3 + k) * size_4 + l) * size_5;
	  for (m=0; m<size_5; m++){
	    buffer[i][j][k][l][m] = buffer[0][0][0][0][0] + ((((i * size_2 + j) * size_3 + k) * size_4 + l) * size_5 + m) * size_6;
	  }
	}
      }
    }
  }

  return buffer;
}

#ifdef kcomp
double**** Allocate4D_double(int size_1, int size_2, int size_3, int size_4)
#else
static inline double**** Allocate4D_double(int size_1, int size_2, int size_3, int size_4)
#endif
{
  int i, j, k;

  double**** buffer = (double****)malloc(sizeof(double***)*size_1);
  buffer[0] = (double***)malloc(sizeof(double**)*size_1*size_2);
  buffer[0][0] = (double**)malloc(sizeof(double*)*size_1*size_2*size_3);
  buffer[0][0][0] = (double*)malloc(sizeof(double)*size_1*size_2*size_3*size_4);

  for (i=0; i<size_1; i++){
    buffer[i] = buffer[0] + i * size_2;
    for (j=0; j<size_2; j++){
      buffer[i][j] = buffer[0][0] + (i * size_2 + j) * size_3;
      for (k=0; k<size_3; k++){
	buffer[i][j][k] = buffer[0][0][0] + ((i * size_2 + j) * size_3 + k) * size_4;
      }
    }
  }

  return buffer;
}

void Free6D_dcomplex(dcomplex****** buffer)
{
  free(buffer[0][0][0][0][0]);
  free(buffer[0][0][0][0]);
  free(buffer[0][0][0]);
  free(buffer[0][0]);
  free(buffer[0]);
  free(buffer);
}

void Free4D_double(double**** buffer)
{
  free(buffer[0][0][0]);
  free(buffer[0][0]);
  free(buffer[0]);
  free(buffer);
}

/* Only selected PAO shells enter the two-center integrals. Each pair
   clears its active shells before expansion, including reused storage. */
PairBasis Pair_Basis(void)
{
  PairBasis b = {1,1,1};
  for (int species=0; species<SpeciesNum; species++){
    for (int l=0; l<=Spe_MaxL_Basis[species]; l++){
      int n = Spe_Num_Basis[species][l];
      if (n>0 && l>=b.channels) b.channels = l+1;
      if (n>b.radial) b.radial = n;
    }
  }
  b.width = 2*b.channels-1;
  return b;
}

size_t Pair_Orbital_Size(PairBasis b)
{
  size_t rows = (size_t)b.channels*b.radial*b.width;
  return rows*rows;
}

/* Keep a valid base for deallocation even with an empty projector list. */
static int projector_columns(int count)
{
  return count==0 ? 1 : count;
}

void Report_Projector_Workspace(const char *name, PairBasis b, int count, int max_l)
{
  const char *labels[] = {"SumNL0","SumNLr0","TmpNL","TmpNLr","TmpNLt","TmpNLp"};
  size_t radial = (size_t)b.channels*b.radial*projector_columns(count);
  size_t angular = radial*b.width*(2*max_l+1);
  for (int i=0; i<6; i++){
    char label[64];
    snprintf(label,sizeof(label),"%s: %s",name,labels[i]);
    PrintMemory(label,i<2 ? sizeof(double)*radial : sizeof(dcomplex)*angular,NULL);
  }
}

PairComponents Projector_Components(const PairOrbitals *t, int count, int max_l)
{
  PairBasis b = t->basis;
  PairComponents c = {0};
  count = projector_columns(count);
  c.projector = Allocate6D_dcomplex(4,b.channels,b.radial,b.width,count,2*max_l+1);
  c.radial = Allocate4D_double(2,b.channels,b.radial,count);
  c.quadrature = Force_Buffer(t->points,2*sizeof(double),0);
  c.transforms = Pair_Transforms(1,b.width,2*max_l+1);
  return c;
}

PairComponents Orbital_Components(PairBasis b)
{
  PairComponents c = {0};
  for (int i=0; i<4; i++)
    c.orbitals[i] = Allocate6D_dcomplex(b.channels,b.radial,b.width,b.channels,b.radial,b.width);
  return c;
}

void Free_Pair_Components(PairComponents *c)
{
  if (c->projector){
    Free6D_dcomplex(c->projector);
    Free4D_double(c->radial);
    free(c->quadrature);
    Free_Spin_Orbitals(c->transforms);
  }
  else{
    for (int i=0; i<4; i++) Free6D_dcomplex(c->orbitals[i]);
  }
}
