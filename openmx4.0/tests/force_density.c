/* A ring of atoms with unequal orbital counts and separate spin channels. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "../source/openmx_common.h"
#include "../source/eh0.h"

typedef struct {
  double data[4][2][2][2];
  double *row[4][2][2];
  double **block[4][2];
  double ***local[4][2];
  double ****channel[4];
} Fixture;

static double element(int atom, int channel, int h, int i, int j)
{
  return 10000.0*atom + 1000*channel + 100*h + 10*i + j;
}

static void prepare(Fixture *f, int atom, int offset)
{
  for (int c=0; c<4; c++){
    f->channel[c] = f->local[c];
    f->local[c][1] = f->block[c];
    for (int h=0; h<2; h++){
      f->block[c][h] = f->row[c][h];
      for (int i=0; i<2; i++){
        f->row[c][h][i] = f->data[c][h][i];
        for (int j=0; j<2; j++) f->data[c][h][i][j] = element(atom, c+offset, h, i, j);
      }
    }
  }
}

static int verify(double *****view, Fixture *f, int channels, int offset)
{
  for (int c=0; c<channels; c++){
    if (view[c][1]!=f->local[c][1]) return 1;
    for (int a=1; a<=1+MatomnumF; a++){
      int atom = F_M2G[a];
      for (int h=0; h<2; h++){
        int other = natn[atom][h];
        for (int i=0; i<=WhatSpecies[atom]; i++)
          for (int j=0; j<=WhatSpecies[other]; j++)
            if (view[c][a][h][i][j]!=element(atom, c+offset, h, i, j)) return 1;
      }
    }
  }
  return 0;
}

/* The rows of a received atom start at zero, so the first collection
   leaves the owner unchanged. Returning a copy of the owned rows
   must double them once per receiving rank. */
static int check_collection(Fixture *f, const int *orbitals, int atom)
{
  double *****rows = Add_Neighbor_Rows(f->channel, 4, orbitals, NULL);
  Collect_Atom_Matrix(rows, 4, orbitals, FirstShell);
  Exchange_Atom_Matrix(rows, 4, orbitals, FirstShell);
  int failed = verify(rows, f, 4, 0);
  Collect_Atom_Matrix(rows, 4, orbitals, FirstShell);
  Free_Neighbor_Rows(rows, 4);
  for (int k=0; k<32; k++){
    int c = k/8, h = k/4%2, i = k/2%2, j = k%2;
    double value = element(atom, c, h, i, j);
    int used = i<orbitals[WhatSpecies[atom]] && j<orbitals[WhatSpecies[natn[atom][h]]];
    if (f->data[c][h][i][j]!=(used && MatomnumF ? 2.0*value : value)) failed = 1;
  }
  return failed;
}

/* Two active workers in a larger allocation. Keep the incoming tensor
   and the scalar prefactor when reducing all nine components. */
static int check_stress(void)
{
  StressPart *parts = Thread_Stress(5);
  double total[9];
  for (int i=0; i<9; i++){
    total[i] = -1.0;
    parts[0][i] = i;
    parts[1][i] = i+2;
  }
  Sum_Thread_Stress(parts, 5, 0.5, total);
  Sum_Thread_Stress(parts, 5, 1.0, total);
  free(parts);
  for (int i=0; i<9; i++) if (total[i]!=i) return 1;
  return 0;
}

/* One quadrature point a unit distance from the bond axis. All samples
   are in the Coulomb tail, so the integral is known without interpolation.
   The two periodic images cancel in the gradient but add in the virial. */
static int check_eh0(void)
{
  int map[] = {0,1}, species[] = {0,0,1}, last[] = {0,3,1};
  int first[] = {1,2,1,1}, second[] = {2,1}, *neighbors[] = {NULL,first,second};
  int cells[] = {0,0,1,2}, *images[] = {NULL,cells,cells};
  int reverse[] = {0,1,3,2};
  int *indices[] = {reverse,reverse+1,reverse+2,reverse+3}, **lookup[] = {NULL,indices};
  double origin[4] = {0}, other[4] = {0}, *positions[] = {NULL,origin,other};
  double plus[] = {0,0,3,0}, minus[] = {0,0,-3,0}, *shifts[] = {origin,plus,minus};
  double distances[] = {0,3,3,3}, *lengths[] = {NULL,distances,distances};
  double elapsed[3] = {0}, unit = 1.0, zero = 0.0;
  double *ones[] = {&unit,&unit}, *zeros[] = {&zero,&zero};
  double charge[] = {2,3}, volume[] = {1,2}, ab[] = {1,2}, ba[] = {3,1};
  double *scaling[] = {ab,ba};
  int grids[] = {0,1}, count[] = {1,1};

  Matomnum = 1;
  M2G = map;
  WhatSpecies = species;
  FNAN = last;
  natn = neighbors;
  ncn = images;
  RMI1 = lookup;
  Dis = lengths;
  atv = shifts;
  Gxyz = positions;
  time_per_atom = elapsed;
  Spe_Core_Charge = charge;
  Spe_Num_Mesh_VPS = TGN_EH0 = count;
  Spe_Spe2Ban = grids;
  Spe_VPS_XV = Spe_VPS_RV = Spe_VH_Atom = zeros;
  GridX_EH0 = Arho_EH0 = Wt_EH0 = ones;
  GridY_EH0 = GridZ_EH0 = zeros;
  dv_EH0 = volume;
  EH0_scaling = scaling;
  alloc_first[32] = 0;

  int capacity = omp_get_max_threads(), failed = 0;
  StressPart *parts = Thread_Stress(capacity);
  for (int step=0; step<2; step++){
    double d = 3.0+step, r = sqrt(1.0+d*d), image = sqrt(10.0);
    distances[1] = d;
    other[1] = -d;
    EH0Atom atoms[2];
    StressPart stress = {0};
    Evaluate_EH0(0, atoms, parts);
    Sum_Thread_Stress(parts, capacity, 1.0, stress);
    /* The ordered cross terms have weights 2*3 and 3*2*2. */
    double energy = -1.0-4.5/r-2.0/image, gradient = 9.0*d/(r*r*r);
    if (!(fabs(atoms[1].energy-energy)<1e-13 &&
          fabs(atoms[1].gradient[0]-gradient)<1e-13 &&
          atoms[1].gradient[1]==0.0 && atoms[1].gradient[2]==0.0)) failed = 1;
    for (int k=0; k<9; k++){
      double expected = k==0 ? 0.5*gradient*d : k==4 ? 18.0/(image*image*image) : 0.0;
      if (!(fabs(stress[k]-expected)<1e-13)) failed = 1;
    }
  }
  Matomnum = 0;
  Evaluate_EH0(0, NULL, parts);
  free(parts);
  if (failed) fprintf(stderr, "Atomic Hartree quadrature check failed.\n");
  return failed;
}

int main(int argc, char **argv)
{
  int rank, ranks;
  MPI_Init(&argc, &argv);
  mpi_comm_level1 = MPI_COMM_WORLD;
  MPI_Comm_rank(mpi_comm_level1, &rank);
  MPI_Comm_size(mpi_comm_level1, &ranks);
  int previous = (rank+ranks-1)%ranks, next = (rank+1)%ranks;
  int counts[] = {1, 2}, map[] = {0, rank+1, previous+1}, local = 1;
  int species[ranks+1], last[ranks+1], pairs[ranks+1][2], *neighbors[ranks+1];
  int send[ranks], receive[ranks], first[ranks];
  int *local_ids[ranks], *global_ids[ranks], *received_ids[ranks];
  for (int r=0; r<ranks; r++){
    int a = r+1;
    neighbors[a] = pairs[a];
    pairs[a][0] = a;
    pairs[a][1] = (r+1)%ranks+1;
    last[a] = 1;
    species[a] = r%2;
    send[r] = ranks>1 && r==next;
    receive[r] = ranks>1 && r==previous;
    first[r] = 2;
    local_ids[r] = &local;
    global_ids[r] = &map[1];
    received_ids[r] = &map[2];
  }
  Matomnum = 1;
  MatomnumF = ranks>1;
  Spe_Total_CNO = counts;
  F_M2G = map;
  FNAN = last;
  natn = neighbors;
  WhatSpecies = species;
  F_Snd_Num = send;
  F_Rcv_Num = receive;
  F_TopMAN = first;
  Snd_MAN = local_ids;
  Snd_GAN = global_ids;
  Rcv_GAN = received_ids;

  Fixture real, imag;
  prepare(&real, rank+1, 0);
  prepare(&imag, rank+1, 4);
  double *****history[] = {imag.channel};
  iDM = history;
  int failed = check_stress();
  const int modes[] = {0, 1, 3};
  for (int i=0; i<3; i++){
    SpinP_switch = modes[i];
    SO_switch = modes[i]==3;
    ForceDensity view = Prepare_Force_Density(real.channel, 0, 0);
    failed |= verify(view.real, &real, modes[i]+1, 0);
    failed |= SO_switch ? verify(view.imag, &imag, 2, 4) : view.imag!=NULL;
    if (SO_switch && ranks>1){
      /* Reuse the received rows as buffer atoms. Invalidate a component
         on every channel so a missing second transfer cannot pass. */
      int none[ranks];
      for (int r=0; r<ranks; r++) none[r] = 0;
      for (int c=0; c<4; c++) view.real[c][2][0][0][0] = NAN;
      S_Snd_Num = F_Snd_Num;
      S_Rcv_Num = F_Rcv_Num;
      S_TopMAN = F_TopMAN;
      F_Snd_Num = F_Rcv_Num = none;
      F_TopMAN = NULL;
      Exchange_Atom_Matrix(view.real,4,counts,SecondShell);
      failed |= verify(view.real,&real,4,0);
      F_Snd_Num = send;
      F_Rcv_Num = receive;
      F_TopMAN = first;
    }
    Free_Force_Density(view);
  }
  failed |= check_collection(&real, counts, rank+1);
  failed |= check_eh0();
  MPI_Allreduce(MPI_IN_PLACE, &failed, 1, MPI_INT, MPI_MAX, mpi_comm_level1);
  if (!rank && !failed) printf("Force density checks passed on %d ranks\n", ranks);
  MPI_Finalize();
  return failed ? EXIT_FAILURE : EXIT_SUCCESS;
}
