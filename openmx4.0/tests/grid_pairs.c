/* Compare the density and the forces contracted on the real space grid
   with direct sums over pairs of orbitals. The atoms lie on a periodic
   line of points and have one, four and eight orbitals. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "../source/openmx_common.h"
#include "../source/force_density.h"
#include "../source/atom_grid.h"

enum { Sites = 3, Length = 12, Reach = 4, Images = 2*Reach+1, Mesh = 60 };
static const double position[] = {0.0, 1.3, 5.2, 8.9}, extent[] = {0.0, 9.0, 11.0, 7.5};

#define SITE_TABLES(X) \
  X(M2G) X(F_M2G) X(F_G2M) X(G2ID) X(WhatSpecies) X(Gxyz) X(time_per_atom) X(FNAN) X(natn) X(ncn) \
  X(RMI1) X(NumOLG) X(GListTAtoms1) X(GListTAtoms2) X(GridN_Atom) X(GridListAtom) X(CellListAtom) \
  X(MGridListAtom) X(Orbs_Grid) X(Spe_Total_NO) X(Spe_Total_CNO) X(Spe_MaxL_Basis) X(Spe_Num_Basis) \
  X(Spe_Num_Mesh_PAO) X(Spe_PAO_XV) X(Spe_PAO_RV) X(Spe_PAO_RWF)

static double uniform(void)
{
  return rand()/(double)RAND_MAX-0.5;
}

static double *random_values(size_t count)
{
  double *values = Force_Buffer(count, sizeof(*values), 0);
  for (size_t k=0; k<count; k++) values[k] = uniform();
  return values;
}

/* Smooth radial functions for one shell of s and at most one of p type,
   each repeated for the last species. */
static void prepare_species(int s)
{
  const int shells = s==3 ? 2 : 1, last = s==1 ? 0 : 1;
  Spe_MaxL_Basis[s] = last;
  Spe_Total_NO[s] = Spe_Total_CNO[s] = shells*(last+1)*(last+1);
  Spe_Num_Mesh_PAO[s] = Mesh;
  Spe_Num_Basis[s] = Force_Zeros(last+1, sizeof(int));
  Spe_PAO_XV[s] = Force_Zeros(Mesh, sizeof(double));
  Spe_PAO_RV[s] = Force_Zeros(Mesh, sizeof(double));
  Spe_PAO_RWF[s] = Force_Zeros(last+1, sizeof(double **));
  for (int k=0; k<Mesh; k++){
    Spe_PAO_XV[s][k] = -4.0+0.12*k;
    Spe_PAO_RV[s][k] = exp(Spe_PAO_XV[s][k]);
  }
  for (int l=0; l<=last; l++){
    Spe_Num_Basis[s][l] = shells;
    Spe_PAO_RWF[s][l] = Force_Zeros(shells, sizeof(double *));
    for (int n=0; n<shells; n++){
      Spe_PAO_RWF[s][l][n] = Force_Zeros(Mesh, sizeof(double));
      for (int k=0; k<Mesh; k++)
        Spe_PAO_RWF[s][l][n][k] = pow(Spe_PAO_RV[s][k],l)*exp(-0.1*(s+n)*Spe_PAO_RV[s][k]);
    }
  }
}

/* Points of a pair in the order of the grid. The arrays may be NULL. */
static int overlap_points(int a, int b, int shift, int *left, int *right)
{
  int count = 0;
  for (int j=0; j<GridN_Atom[b]; j++)
    for (int i=0; i<GridN_Atom[a]; i++){
      if (GridListAtom[a][i]!=GridListAtom[b][j] || CellListAtom[a][i]!=CellListAtom[b][j]+shift) continue;
      if (left) left[count] = i;
      if (right) right[count] = j;
      count++;
    }
  return count;
}

static void prepare_line(void)
{
#define NEW_TABLE(table) table = Force_Zeros(Sites+1, sizeof(*table));
  SITE_TABLES(NEW_TABLE)
  Matomnum = atomnum = Sites;
  Ngrid1 = Length;
  Ngrid2 = Ngrid3 = 1;
  gtv[1][1] = GridVol = 1.0;
  List_YOUSO[7] = 8;
  List_YOUSO[24] = 2;
  List_YOUSO[25] = 1;
  F_Vxc_flag = F_dVHart_flag = ProExpn_VNA = 1;
  atv = Force_Zeros(Images, sizeof(*atv));
  atv_ijk = Force_Zeros(Images, sizeof(*atv_ijk));
  for (int n=0; n<Images; n++){
    atv[n] = Force_Zeros(4, sizeof(double));
    atv_ijk[n] = Force_Zeros(4, sizeof(int));
    atv_ijk[n][1] = n-Reach;
    atv[n][1] = Length*(n-Reach);
  }
  Num_Rcv_Grid_A2B = Force_Zeros(1, sizeof(int));
  for (int a=1; a<=Sites; a++){
    M2G[a] = F_M2G[a] = F_G2M[a] = WhatSpecies[a] = a;
    prepare_species(a);
    Gxyz[a] = Force_Zeros(60, sizeof(double));
    Gxyz[a][1] = position[a];
    Gxyz[a][2] = 0.4*a;
    GridListAtom[a] = MGridListAtom[a] = Force_Zeros(Length*Images, sizeof(int));
    CellListAtom[a] = Force_Zeros(Length*Images, sizeof(int));
    for (int k=0; k<Length*Images; k++){
      if (fabs(k/Images+Length*(k%Images-Reach)-position[a])>extent[a]) continue;
      GridListAtom[a][GridN_Atom[a]] = k/Images;
      CellListAtom[a][GridN_Atom[a]++] = k%Images;
    }
    Num_Rcv_Grid_A2B[0] += GridN_Atom[a];
    if (Max_GridN_Atom<GridN_Atom[a]) Max_GridN_Atom = GridN_Atom[a];
    Orbs_Grid[a] = Force_Zeros(GridN_Atom[a], sizeof(*Orbs_Grid[a]));
    for (int p=0; p<GridN_Atom[a]; p++){
      Orbs_Grid[a][p] = Force_Zeros(8, sizeof(Type_Orbs_Grid));
      for (int i=0; i<8; i++) Orbs_Grid[a][p][i] = uniform();
    }
  }
  for (int a=1; a<=Sites; a++){
    const int candidates = Sites*Images;
    natn[a] = Force_Zeros(candidates, sizeof(int));
    ncn[a] = Force_Zeros(candidates, sizeof(int));
    NumOLG[a] = Force_Zeros(candidates, sizeof(int));
    GListTAtoms1[a] = Force_Zeros(candidates, sizeof(int *));
    GListTAtoms2[a] = Force_Zeros(candidates, sizeof(int *));
    RMI1[a] = Force_Zeros(candidates, sizeof(int *));
    int h = 0;
    for (int k=0; k<candidates; k++){
      /* The central atom comes first. */
      int b = 1+(a-1+k/Images)%Sites, shift = (k%Images+Reach)%Images-Reach;
      int count = overlap_points(a, b, shift, NULL, NULL);
      if (!count) continue;
      natn[a][h] = b;
      ncn[a][h] = shift+Reach;
      NumOLG[a][h] = count;
      if (Max_NumOLG<count) Max_NumOLG = count;
      GListTAtoms1[a][h] = Force_Zeros(count, sizeof(int));
      GListTAtoms2[a][h] = Force_Zeros(count, sizeof(int));
      overlap_points(a, b, shift, GListTAtoms1[a][h], GListTAtoms2[a][h]);
      FNAN[a] = h++;
    }
  }
  for (int a=1; a<=Sites; a++)
    for (int h=0; h<=FNAN[a]; h++){
      int b = natn[a][h], k = FNAN[b];
      while (natn[b][k]!=a || ncn[b][k]+ncn[a][h]!=2*Reach) k--;
      RMI1[a][h] = Force_Zeros(1, sizeof(int));
      RMI1[a][h][0] = k;
    }
}

typedef struct {
  double density[4][Length], force[Sites+1][3], strain[9];
} Sums;

/* Direct sums over all overlap points and orbitals of each pair. */
static void add_pair(Sums *sums, int a, int h, struct WORK_DORBITAL work)
{
  const int b = natn[a][h], rows = Spe_Total_CNO[a], cols = Spe_Total_CNO[b];
  double value[4][8], *chi[4] = {value[0],value[1],value[2],value[3]}, delta[3];
  for (int q=0; q<NumOLG[a][h]; q++){
    const int p = GListTAtoms1[a][h][q], point = GridListAtom[a][p];
    const Type_Orbs_Grid *left = Orbs_Grid[a][p], *right = Orbs_Grid[b][GListTAtoms2[a][h][q]];
    atom_grid_displacement(a, p, delta);
    Get_dOrbitals_work(a, delta[0], delta[1], delta[2], chi, work);
    for (int k=0; k<(SpinP_switch+1)*rows*cols; k++){
      const int s = k/(rows*cols), i = k/cols%rows, j = k%cols;
      const double potential = Vxc_Grid[s][point]+(s<2 ? dVHart_Grid[point] : 0.0);
      const double weight = !SpinP_switch || s==2 ? 4.0 : s<2 ? 2.0 : -4.0;
      const double term = DM[0][s][a][h][i][j]*right[j];
      sums->density[s][point] += left[i]*term;
      for (int d=0; d<3; d++){
        double pull = weight*potential*chi[d+1][i]*term;
        sums->force[a][d] += pull;
        for (int t=0; t<3; t++) sums->strain[3*d+t] -= delta[t]*pull;
      }
    }
  }
}

static double largest_difference(const double *x, const double *y, int count)
{
  double largest = 0.0;
  for (int k=0; k<count; k++) largest = fmax(largest, fabs(x[k]-y[k]));
  return largest;
}

int main(int argc, char **argv)
{
  const int spins[] = {0,1,3};
  int failed = 0;
  MPI_Init(&argc, &argv);
  mpi_comm_level1 = MPI_COMM_SELF;
  srand(11);
  prepare_line();
  struct WORK_DORBITAL work;
  Get_dOrbitals_init(&work);
  dVHart_Grid = random_values(Length);
  Vxc_Grid = Force_Zeros(4, sizeof(double *));
  DM = Force_Zeros(1, sizeof(*DM));
  DM[0] = Force_Zeros(4, sizeof(*DM[0]));
  for (int s=0; s<4; s++){
    Vxc_Grid[s] = random_values(Length);
    DM[0][s] = Force_Zeros(Sites+1, sizeof(double ***));
    for (int a=1; a<=Sites; a++){
      DM[0][s][a] = Force_Zeros(FNAN[a]+1, sizeof(double **));
      for (int h=0; h<=FNAN[a]; h++){
        DM[0][s][a][h] = Force_Zeros(Spe_Total_CNO[a], sizeof(double *));
        for (int i=0; i<Spe_Total_CNO[a]; i++) DM[0][s][a][h][i] = random_values(Spe_Total_CNO[natn[a][h]]);
      }
    }
  }
  for (int n=0; n<3; n++){
    SpinP_switch = spins[n];
    Sums direct = {{{0.0}}}, found = {{{0.0}}};
    for (int a=1; a<=Sites; a++)
      for (int h=0; h<=FNAN[a]; h++) add_pair(&direct, a, h, work);
    AtomGrid grid;
    atom_grid_init(&grid, SpinP_switch+1, NULL);
    atom_grid_density(&grid, 0, DM[0]);
    for (int s=0; s<=SpinP_switch; s++)
      for (int a=1; a<=Sites; a++)
        for (int p=0; p<GridN_Atom[a]; p++) found.density[s][GridListAtom[a][p]] += grid.atom[s][a][p];
    atom_grid_free(&grid);
    for (int a=1; a<=Sites; a++) for (int d=0; d<3; d++) Gxyz[a][17+d] = 0.0;
    Integrate_Grid_Gradient(0, NULL, 0);
    for (int a=1; a<=Sites; a++) for (int d=0; d<3; d++) found.force[a][d] = Gxyz[a][17+d];
    Integrate_Grid_Gradient(0, found.strain, 0);
    double density = largest_difference(direct.density[0], found.density[0], 4*Length);
    double force = largest_difference(direct.force[0], found.force[0], 3*(Sites+1));
    double strain = largest_difference(direct.strain, found.strain, 9);
    if (!(density<1e-11 && force<1e-11 && strain<1e-10)){
      fprintf(stderr, "Spin %d: density %.2e force %.2e strain %.2e\n", SpinP_switch, density, force, strain);
      failed = 1;
    }
  }
  Get_dOrbitals_free(work);
  if (!failed) printf("Grid pair checks passed for %d and %d neighbors\n", FNAN[1], FNAN[3]);
  MPI_Finalize();
  return failed ? EXIT_FAILURE : EXIT_SUCCESS;
}
