/* Differentiate the energy of a small periodic model with random projector
   overlaps. The overlaps vary linearly with the interatomic vectors, so
   central differences test the matrix, the forces and the strain derivative. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "../source/openmx_common.h"
#include "../source/neutral_projector.h"

enum { Atoms = 3, Side = 5, Cells = Side*Side*Side, Home = Cells/2, Capacity = 200 };
enum { MaxL = 2, Radial = 2 };

/* Atomic tables of the program, indexed from one. */
#define ATOM_TABLES(X) \
  X(M2G) X(FNAN) X(natn) X(ncn) X(RMI1) X(Dis) X(Gxyz) X(time_per_atom) \
  X(Spe_Atom_Cut1) X(Spe_Total_NO) X(Spe_Total_CNO) X(VNA_proj_ene) \
  X(Spe_Specified_Num) X(Spe_Trans_Orbital) X(CntCoes)
#define ALLOCATE(table) table = Force_Zeros(Atoms+1, sizeof(*table));

static double shift[Atoms+1][3], strain[3][3];

/* Flushing must end with the kernel that requested it. */
static float subnormal(void)
{
  volatile float value = 1.0e-30f;
  return value*1.0e-10f;
}

static double sample(void)
{
  return rand()/(double)RAND_MAX-0.5;
}

/* Vector from an atom to its neighbor and the change of this vector. */
static void bond(int g, int other, int cell, double r[3], double change[3])
{
  for (int d=0; d<3; d++) r[d] = Gxyz[other][d+1]+atv[cell][d+1]-Gxyz[g][d+1];
  for (int d=0; d<3; d++)
    change[d] = shift[other][d]-shift[g][d]+strain[d][0]*r[0]+strain[d][1]*r[1]+strain[d][2]*r[2];
}

/* Projectors are ordered by angular momentum, radial index and component. */
static double projected_element(int c, int h, int i, int q, int j)
{
  const int width = Neutral_Projectors();
  double r[3], left[3], right[3], sum = 0.0;
  bond(c, natn[c][h], ncn[c][h], r, left);
  bond(c, natn[c][q], ncn[c][q], r, right);
  for (int p=0; p<width; p++){
    int l = (int)sqrt((double)p/Radial), radial = (p-Radial*l*l)/(2*l+1);
    double a = Neutral_Overlap(0,c,h)[i*width+p], b = Neutral_Overlap(0,c,q)[j*width+p];
    for (int d=0; d<3; d++){
      a += left[d]*Neutral_Overlap(d+1,c,h)[i*width+p];
      b += right[d]*Neutral_Overlap(d+1,c,q)[j*width+p];
    }
    sum += VNA_proj_ene[c][l][radial]*a*b;
  }
  return sum;
}

static double energy(double ****population)
{
  double sum = 0.0;
  for (int c=1; c<=Atoms; c++){
    for (int h=0; h<=FNAN[c]; h++){
      double r[3], u[3];
      bond(c, natn[c][h], ncn[c][h], r, u);
      for (int k=0; k<Spe_Total_NO[c]*Spe_Total_NO[c]; k++){
        double value = HVNA2[0][c][h][0][k];
        for (int d=0; d<3; d++) value -= u[d]*HVNA2[d+1][c][h][0][k];
        sum += population[c][0][0][k]*value;
      }
      for (int q=0; q<=FNAN[c]; q++){
        int a = natn[c][h], pair = RMI1[c][h][q];
        if (pair<0 || h==q) continue;
        for (int i=0; i<Spe_Total_NO[a]; i++)
          for (int j=0; j<Spe_Total_NO[natn[c][q]]; j++)
            sum += population[a][pair][i][j]*projected_element(c,h,i,q,j);
      }
    }
  }
  return sum;
}

static double difference(double *variable, double ****population)
{
  const double step = 1.0e-3;
  *variable = step;
  double value = energy(population);
  *variable = -step;
  value -= energy(population);
  *variable = 0.0;
  return value/(2.0*step);
}

/* Each block is contiguous. A symmetric matrix takes the second visit
   of a pair from the transpose of the first one. */
enum BlockKind { OnSite, OffSite, Symmetric };
static double *****random_blocks(int channels, const int *orbitals, enum BlockKind kind)
{
  double *****blocks = Force_Zeros(channels, sizeof(*blocks));
  for (int s=0; s<channels; s++){
    blocks[s] = Force_Zeros(Atoms+1, sizeof(*blocks[s]));
    for (int a=1; a<=Atoms; a++){
      blocks[s][a] = Force_Zeros(FNAN[a]+1, sizeof(*blocks[s][a]));
      for (int h=0; h<=FNAN[a]; h++){
        int b = natn[a][h], reverse = RMI1[a][h][0];
        int rows = orbitals[a], cols = orbitals[kind==OnSite ? a : b];
        double **block = blocks[s][a][h] = Force_Zeros(rows, sizeof(*block));
        double *data = Force_Zeros(rows*cols, sizeof(*data));
        for (int k=0; k<rows*cols; k++){
          int i = k/cols, j = k%cols;
          block[i] = data+i*cols;
          int visited = b<a || (b==a && (reverse<h || (h==0 && j<i)));
          data[k] = kind==Symmetric && visited ? blocks[s][b][reverse][j][i] : sample();
        }
      }
    }
  }
  return blocks;
}

/* Orbital population in the primitive basis, summed over both spins. */
static double ****populations(double *****density)
{
  double ****sum = random_blocks(1, Spe_Total_NO, OffSite)[0];
  double *****full = Cnt_switch ? Primitive_Density(density,2) : density;
  for (int a=1; a<=Atoms; a++)
    for (int h=0; h<=FNAN[a]; h++)
      for (int i=0; i<Spe_Total_NO[a]; i++)
        for (int j=0; j<Spe_Total_NO[natn[a][h]]; j++)
          sum[a][h][i][j] = full[0][a][h][i][j]+full[SpinP_switch ? 1 : 0][a][h][i][j];
  if (Cnt_switch) Free_Primitive_Density(full, 2);
  return sum;
}

/* Three atoms with one, four and five orbitals in a skewed cell. The
   neighbor lists stop before the region where the interaction is damped. */
static void prepare_model(void)
{
  const double cell[3][3] = {{5.1,0.2,-0.3},{0.4,5.6,0.1},{-0.2,0.7,4.9}};
  const int orbitals[] = {0,1,4,5};
  ATOM_TABLES(ALLOCATE)
  Matomnum = atomnum = Atoms;
  F_M2G = F_G2M = WhatSpecies = M2G;
  List_YOUSO[7] = 5;
  List_YOUSO[34] = Radial;
  List_YOUSO[35] = MaxL;
  atv = Force_Zeros(Cells, sizeof(*atv));
  for (int n=0; n<Cells; n++){
    int index[] = {n/(Side*Side)-Side/2, n/Side%Side-Side/2, n%Side-Side/2};
    atv[n] = Force_Zeros(4, sizeof(double));
    for (int d=0; d<9; d++) atv[n][d%3+1] += index[d/3]*cell[d/3][d%3];
  }
  for (int a=1; a<=Atoms; a++){
    M2G[a] = a;
    Spe_Atom_Cut1[a] = 2.0+0.4*a;
    Spe_Total_NO[a] = orbitals[a];
    Gxyz[a] = Force_Zeros(60, sizeof(double));
    for (int d=1; d<=3; d++) Gxyz[a][d] = 5.0*sample();
    VNA_proj_ene[a] = Force_Zeros(MaxL+1, sizeof(double *));
    for (int l=0; l<=MaxL; l++){
      VNA_proj_ene[a][l] = Force_Zeros(Radial, sizeof(double));
      for (int r=0; r<Radial; r++) VNA_proj_ene[a][l][r] = sample();
    }
    /* Each contracted orbital mixes every a-th primitive one. */
    int count = Spe_Total_CNO[a] = a;
    Spe_Specified_Num[a] = Force_Zeros(count, sizeof(int));
    Spe_Trans_Orbital[a] = Force_Zeros(count, sizeof(int *));
    CntCoes[a] = Force_Zeros(count, sizeof(double *));
    for (int i=0; i<count; i++){
      Spe_Trans_Orbital[a][i] = Force_Zeros(orbitals[a], sizeof(int));
      CntCoes[a][i] = Force_Zeros(orbitals[a], sizeof(double));
      for (int p=i; p<orbitals[a]; p+=count){
        int n = Spe_Specified_Num[a][i]++;
        Spe_Trans_Orbital[a][i][n] = p;
        CntCoes[a][i][n] = sample();
      }
    }
  }
  for (int a=1; a<=Atoms; a++){
    natn[a] = Force_Zeros(Capacity, sizeof(int));
    ncn[a] = Force_Zeros(Capacity, sizeof(int));
    Dis[a] = Force_Zeros(Capacity, sizeof(double));
    natn[a][0] = a;
    ncn[a][0] = Home;
    for (int k=0; k<Atoms*Cells; k++){
      int b = 1+k/Cells, n = k%Cells;
      double r[3], change[3];
      bond(a, b, n, r, change);
      double distance = sqrt(r[0]*r[0]+r[1]*r[1]+r[2]*r[2]);
      if ((a==b && n==Home) || distance>=Spe_Atom_Cut1[a]+Spe_Atom_Cut1[b]-1.0) continue;
      natn[a][++FNAN[a]] = b;
      ncn[a][FNAN[a]] = n;
      Dis[a][FNAN[a]] = distance;
    }
  }
  for (int c=1; c<=Atoms; c++){
    RMI1[c] = Force_Zeros(FNAN[c]+1, sizeof(*RMI1[c]));
    for (int h=0; h<=FNAN[c]; h++){
      RMI1[c][h] = Force_Zeros(FNAN[c]+1, sizeof(int));
      for (int q=0; q<=FNAN[c]; q++){
        int a = natn[c][h], k = FNAN[a];
        while (k>=0 && (natn[a][k]!=natn[c][q] || ncn[c][h]+ncn[a][k]-Home!=ncn[c][q])) k--;
        RMI1[c][h][q] = k;
      }
    }
  }
}

int main(int argc, char **argv)
{
  const struct { int spin, contracted; } cases[] = {{0,0},{1,0},{3,0},{0,1}};
  int failed = 0, count = 0;
  MPI_Init(&argc, &argv);
  mpi_comm_level1 = MPI_COMM_SELF;
  srand(7);
  prepare_model();
  Allocate_Neutral_Overlaps();
  for (int c=1; c<=Atoms; c++)
    for (int h=0; h<=FNAN[c]; h++, count++){
      int size = Spe_Total_NO[natn[c][h]]*Neutral_Projectors();
      /* The integrals on one site do not depend on its position. Short
         mantissas keep the single-precision products exact. */
      for (int k=0; k<4*size; k++)
        Neutral_Overlap(k/size,c,h)[k%size] = h || k<size ? rint(2048.0*sample())/2048.0 : 0.0;
    }
  HVNA2 = random_blocks(4, Spe_Total_NO, OnSite);
  HVNA = random_blocks(1, Spe_Total_NO, OffSite)[0];
  float tiny = subnormal();
  Neutral_Matrix(HVNA);
  failed |= subnormal()!=tiny;
  double *****primitive = random_blocks(4, Spe_Total_NO, Symmetric);
  double *****contracted = random_blocks(4, Spe_Total_CNO, Symmetric);

  for (int n=0; n<4; n++){
    SpinP_switch = cases[n].spin;
    Cnt_switch = cases[n].contracted;
    ForceDensity density = {Cnt_switch ? contracted : primitive, NULL};
    double ****population = populations(density.real);
    double tensor[9], separate[9], sum = 0.0, error[3] = {0.0};
    for (int a=1; a<=Atoms; a++){
      for (int d=0; d<3; d++) Gxyz[a][17+d] = 0.0;
      for (int h=0; h<=FNAN[a]; h++){
        double *onsite = HVNA2[0][a][h][0], *value = HVNA[a][h][0];
        for (int k=0; k<Spe_Total_NO[a]*Spe_Total_NO[a]; k++) sum += population[a][0][0][k]*onsite[k];
        for (int k=0; h && k<Spe_Total_NO[a]*Spe_Total_NO[natn[a][h]]; k++) sum += population[a][h][0][k]*value[k];
      }
    }
    error[0] = fabs(sum-energy(population));
    Neutral_Derivatives(density, 1, tensor);
    Neutral_Derivatives(density, 0, separate);
    for (int k=0; k<3*Atoms; k++)
      error[1] = fmax(error[1], fabs(Gxyz[1+k/3][17+k%3]-difference(&shift[1+k/3][k%3],population)));
    for (int k=0; k<9; k++){
      error[2] = fmax(error[2], fabs(tensor[k]-difference(&strain[k/3][k%3],population)));
      error[2] = fmax(error[2], fabs(tensor[k]-separate[k]));
    }
    if (!(error[0]<1e-11 && error[1]<1e-5 && error[2]<1e-4)){
      fprintf(stderr, "Case %d: energy %.2e force %.2e strain %.2e\n", n, error[0], error[1], error[2]);
      failed = 1;
    }
  }
  Free_Neutral_Overlaps();
  if (!failed) printf("Neutral projector checks passed for %d pairs\n", count);
  MPI_Finalize();
  return failed ? EXIT_FAILURE : EXIT_SUCCESS;
}
