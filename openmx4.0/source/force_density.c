/* Orbital matrix exchange and first-neighbor derivatives. */
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "openmx_common.h"
#include "force_density.h"

static void matrix_failure(const char *message)
{
  fprintf(stderr, "Orbital matrix: %s\n", message);
  MPI_Abort(mpi_comm_level1, EXIT_FAILURE);
  exit(EXIT_FAILURE);
}

void *Force_Buffer(size_t count, size_t size, int clear)
{
  if (!count) return NULL;
  void *p = NULL;
  if (size && count<=SIZE_MAX/size) p = clear ? calloc(count, size) : malloc(count*size);
  if (!p){
    fprintf(stderr, "Cannot allocate derivative workspace.\n");
    /* MPI_Init permits MPI calls only on the initializing thread. */
    abort();
  }
  return p;
}

double *Aligned_Buffer(size_t count)
{
  const size_t line = 64/sizeof(double);
  void *p = NULL;
  if (posix_memalign(&p, 64, (count+line-1)/line*64)){
    fprintf(stderr, "Cannot allocate matrix workspace.\n");
    abort();
  }
  return p;
}

void Force_Components(double **x, double **y, double **z)
{
  size_t n = (size_t)Matomnum+1;
  *x = Force_Buffer(n, 3*sizeof(double), 0);
  *y = *x+n;
  *z = *y+n;
}

void Report_Force_Term(const char *label, int rank, int atom, double x, double y, double z)
{
  if (level_stdout<2) return;
  const int width = 15;
  printf("<Force>  force(%s) myid=%2d  Mc_AN=%2d Gc_AN=%2d  %*.12f %*.12f %*.12f\n",
         label, rank, atom, M2G[atom], width, x, width, y, width, z);
  fflush(stdout);
}

/* Unused slots remain zero if the runtime selects a smaller team. */
void Sum_Thread_Stress(StressPart *parts, int capacity, double factor, double total[9])
{
  for (int i=0; i<capacity; i++)
    for (int k=0; k<9; k++){
      total[k] += factor*parts[i][k];
      parts[i][k] = 0.0;
    }
}

/* Preserve typed row pointers for both real and complex matrices. */
#define ORBITAL_PLANES(type, name, allocate) \
static type ***name ## _Sized(size_t planes, size_t n, size_t cols, int clear) \
{ \
  type ***block = Force_Buffer(planes, sizeof(*block), 0); \
  type **rows = Force_Buffer(planes, n*sizeof(*rows), 0); \
  type *data = Force_Buffer(planes*n, cols*sizeof(*data), clear); \
  for (size_t i=0; i<planes; i++) block[i] = rows+i*n; \
  for (size_t i=0; i<planes*n; i++) rows[i] = data+i*cols; \
  return block; \
} \
type ***name(size_t planes) \
{ \
  return name ## _Sized(planes, List_YOUSO[7], List_YOUSO[7], 0); \
} \
void Free_ ## name(type ***block) \
{ \
  free(block[0][0]); \
  free(block[0]); \
  free(block); \
} \
void allocate(type ****x, type ****y, type ****z) \
{ \
  *x = name(9); \
  *y = *x+3; \
  *z = *x+6; \
}

ORBITAL_PLANES(double, Real_Orbitals, Allocate_Real_Gradient)
ORBITAL_PLANES(dcomplex, Spin_Orbitals, Allocate_Gradient)
#undef ORBITAL_PLANES

/* Each integral has a value and three spherical derivatives. */
SpinOrbitalBlock Pair_Transforms(size_t integrals, int rows, int cols)
{
  return Spin_Orbitals_Sized(4*integrals, rows, cols, 0);
}

void Exchange_Buffer(double *data, int send, int to, int recv, int from)
{
  MPI_Status status;
  int actual;
  MPI_Sendrecv(data, send, MPI_DOUBLE, send ? to : MPI_PROC_NULL, 999,
               data+send, recv, MPI_DOUBLE, recv ? from : MPI_PROC_NULL, 999,
               mpi_comm_level1, &status);
  MPI_Get_count(&status, MPI_DOUBLE, &actual);
  if (actual!=recv) matrix_failure("unexpected receive length");
}

/* Owned rows travel to the ranks of the neighboring atoms. Contributions
   to received rows return to the owner along the reverse path. */
enum BlockRows { OwnedRows, ReceivedRows };
enum BlockCopy { PackBlocks, StoreBlocks, AddBlocks };

/* Traverse the same component, atom, neighbor and orbital order when
   counting, packing and unpacking. Select the receive map by the
   requested neighborhood, independently of the allocated capacity. */
static int transfer(double *****matrix, int channels, const int *orbitals, int peer,
                    enum BlockRows side, enum BlockCopy copy, double *buffer, enum AtomShell shell)
{
  const int owned = side==OwnedRows;
  int atoms = owned ? F_Snd_Num[peer] : F_Rcv_Num[peer];
  if (shell==SecondShell) atoms += owned ? S_Snd_Num[peer] : S_Rcv_Num[peer];
  if (!atoms) return 0;
  const int *first = shell==SecondShell ? S_TopMAN : F_TopMAN;
  int count = 0;
  for (int s=0; s<channels; s++){
    for (int n=0; n<atoms; n++){
      int a = owned ? Snd_MAN[peer][n] : first[peer]+n;
      int g = owned ? Snd_GAN[peer][n] : Rcv_GAN[peer][n];
      int rows = orbitals[WhatSpecies[g]];
      for (int h=0; h<=FNAN[g]; h++){
        int cols = orbitals[WhatSpecies[natn[g][h]]];
        if (rows<=0 || cols<=0 || rows>(INT_MAX-count)/cols)
          matrix_failure("invalid MPI block size");
        if (buffer){
          for (int i=0; i<rows; i++){
            double *row = matrix[s][a][h][i];
            double *data = buffer+count+i*cols;
            if (copy==PackBlocks) memcpy(data, row, sizeof(double)*cols);
            else if (copy==StoreBlocks) memcpy(row, data, sizeof(double)*cols);
            else for (int j=0; j<cols; j++) row[j] += data[j];
          }
        }
        count += rows*cols;
      }
    }
  }
  return count;
}

static void exchange(double *****matrix, int channels, const int *orbitals,
                     enum AtomShell shell, enum BlockRows sent)
{
  const enum BlockRows received = sent==OwnedRows ? ReceivedRows : OwnedRows;
  const enum BlockCopy unpack = sent==OwnedRows ? StoreBlocks : AddBlocks;
  int rank, size;
  MPI_Comm_rank(mpi_comm_level1, &rank);
  MPI_Comm_size(mpi_comm_level1, &size);
  for (int step=1; step<size; step++){
    int to = (rank+step)%size;
    int from = (rank-step+size)%size;
    int send = transfer(matrix, channels, orbitals, to, sent, PackBlocks, NULL, shell);
    int recv = transfer(matrix, channels, orbitals, from, received, unpack, NULL, shell);
    if (!send && !recv) continue;
    double *buf = Force_Buffer((size_t)send+recv, sizeof(double), 0);
    if (send) transfer(matrix, channels, orbitals, to, sent, PackBlocks, buf, shell);
    Exchange_Buffer(buf, send, to, recv, from);
    if (recv) transfer(matrix, channels, orbitals, from, received, unpack, buf+send, shell);
    free(buf);
  }
}

void Exchange_Atom_Matrix(double *****matrix, int channels, const int *orbitals,
                          enum AtomShell shell)
{
  exchange(matrix, channels, orbitals, shell, OwnedRows);
}

void Collect_Atom_Matrix(double *****matrix, int channels, const int *orbitals,
                         enum AtomShell shell)
{
  exchange(matrix, channels, orbitals, shell, ReceivedRows);
}

/* Zeroed blocks from the given atom to the last one of the first shell. */
static size_t allocate_rows(double ****matrix, int first, const int *orbitals)
{
  size_t elements = 0;
  for (int a=first; a<=Matomnum+MatomnumF; a++){
    int g = F_M2G[a];
    int rows = orbitals[WhatSpecies[g]];
    matrix[a] = Force_Zeros((size_t)FNAN[g]+1, sizeof(*matrix[a]));
    for (int h=0; h<=FNAN[g]; h++){
      int cols = orbitals[WhatSpecies[natn[g][h]]];
      if (rows<=0 || cols<=0 || rows>INT_MAX/cols) matrix_failure("invalid orbital dimensions");
      double **block = Force_Zeros(rows, sizeof(*block));
      block[0] = Force_Zeros((size_t)rows*cols, sizeof(double));
      for (int i=1; i<rows; i++) block[i] = block[0]+i*cols;
      matrix[a][h] = block;
      elements += (size_t)rows*cols;
    }
  }
  return elements;
}

static void free_rows(double *****matrix, int channels, int first)
{
  if (!matrix) return;
  for (int s=0; s<channels; s++){
    for (int a=first; a<=Matomnum+MatomnumF; a++){
      for (int h=0; h<=FNAN[F_M2G[a]]; h++){
        free(matrix[s][a][h][0]);
        free(matrix[s][a][h]);
      }
      free(matrix[s][a]);
    }
    free(matrix[s]);
  }
  free(matrix);
}

double *****Add_Neighbor_Rows(double *****local, int channels, const int *orbitals,
                              const char *label)
{
  double *****matrix = Force_Zeros(channels, sizeof(*matrix));
  size_t elements = 0;
  for (int s=0; s<channels; s++){
    matrix[s] = Force_Zeros((size_t)Matomnum+MatomnumF+1, sizeof(*matrix[s]));
    for (int a=1; a<=Matomnum; a++) matrix[s][a] = local[s][a];
    elements += allocate_rows(matrix[s], Matomnum+1, orbitals);
  }
  if (label) PrintMemory((char *)label, elements*sizeof(double), NULL);
  return matrix;
}

void Free_Neighbor_Rows(double *****matrix, int channels)
{
  free_rows(matrix, channels, Matomnum+1);
}

/* The transpose of the contraction applied to the integrals. */
double *****Primitive_Density(double *****density, int channels)
{
  double *****matrix = Force_Zeros(channels, sizeof(*matrix));
  for (int s=0; s<channels; s++){
    matrix[s] = Force_Zeros((size_t)Matomnum+MatomnumF+1, sizeof(*matrix[s]));
    allocate_rows(matrix[s], 1, Spe_Total_NO);
#pragma omp parallel for schedule(static)
    for (int a=1; a<=Matomnum; a++){
      int g = M2G[a], left = WhatSpecies[g];
      for (int h=0; h<=FNAN[g]; h++){
        int other = natn[g][h], b = F_G2M[other], right = WhatSpecies[other];
        for (int i=0; i<Spe_Total_CNO[left]; i++){
          for (int p=0; p<Spe_Specified_Num[left][i]; p++){
            double *row = matrix[s][a][h][Spe_Trans_Orbital[left][i][p]];
            for (int j=0; j<Spe_Total_CNO[right]; j++){
              double value = CntCoes[a][i][p]*density[s][a][h][i][j];
              for (int q=0; q<Spe_Specified_Num[right][j]; q++)
                row[Spe_Trans_Orbital[right][j][q]] += value*CntCoes[b][j][q];
            }
          }
        }
      }
    }
  }
  Exchange_Atom_Matrix(matrix, channels, Spe_Total_NO, FirstShell);
  return matrix;
}

void Free_Primitive_Density(double *****matrix, int channels)
{
  free_rows(matrix, channels, 1);
}

static double *****with_neighbors(double *****local, int channels, const char *label)
{
  double *****matrix = Add_Neighbor_Rows(local, channels, Spe_Total_CNO, label);
  Exchange_Atom_Matrix(matrix, channels, Spe_Total_CNO, FirstShell);
  return matrix;
}

ForceDensity Prepare_Force_Density(double *****local, int constraint, int report)
{
  ForceDensity result = {0};
  result.real = with_neighbors(local, SpinP_switch+1, report ? "Force: CDM0" : NULL);
  if (SO_switch || (Hub_U_switch && F_U_flag && SpinP_switch==3) || constraint
      || Zeeman_NCS_switch || Zeeman_NCO_switch)
    result.imag = with_neighbors(iDM[0], 2, report ? "Force: iDM0" : NULL);
  return result;
}

void Free_Force_Density(ForceDensity density)
{
  Free_Neighbor_Rows(density.real, SpinP_switch+1);
  Free_Neighbor_Rows(density.imag, 2);
}

void Prepare_Force_Overlap(double *****kinetic, double *****overlap)
{
  if (Cnt_switch==1){
    for (int k=0; k<4; k++) Cont_Matrix0(kinetic[k], CntH0[k]);
    for (int k=0; k<4; k++) Cont_Matrix0(overlap[k], CntOLP[k]);
  }
  /* The full Hubbard potential acts on primitive orbitals. */
  if (Hub_U_switch==1 && Hub_U_occupation==1)
    Exchange_Atom_Matrix(overlap, 4, Spe_Total_NO, FirstShell);
}

/* Only a differentiated endpoint contributes the radial term. */
int Damping_Gradient(int global, int h, int q, double cutoff, double weight,
                     double distance[4], double slope[3])
{
  if ((h==0)==(q==0)) return 0;
  int neighbor = h ? h : q;
  double r = Dis[global][neighbor];
  if (r>=cutoff) return 0;
  double factor = deri_dampingF(cutoff, r)/weight;
  if (r<1.0e-10) r = 1.0e-10;
  int left = natn[global][h], right = natn[global][q];
  for (int d=1; d<=3; d++){
    double u = Gxyz[left][d]+atv[ncn[global][h]][d];
    double v = Gxyz[right][d]+atv[ncn[global][q]][d];
    distance[d] = u-v;
    slope[d-1] = factor*(h ? v-u : u-v)/r;
  }
  return neighbor;
}

/* The energy density matrix contracts with the same overlap gradient
   for a Cartesian displacement and a homogeneous strain. */
void Overlap_Derivatives(double *****overlap, double *****edm,
                         double *fx, double *fy, double *fz, StressPart *stress)
{
  double *****matrix = Cnt_switch ? CntOLP : overlap;
#pragma omp parallel
  {
    ForceRange range = Force_Range(Matomnum);
    int a, g, species;
    double begin, end;
    while (Next_Force_Atom(&range, &a, &g, &species, &begin)){
      double force[3] = {0.0};
      int other, neighbor;
      for (int h=1; Force_Neighbor(g, h, &other, &neighbor); h++){
        double offset[3];
        if (stress) Neighbor_Offset(g, h, offset);
        for (int i=0; i<Spe_Total_CNO[species]; i++){
          for (int j=0; j<Spe_Total_CNO[neighbor]; j++){
            double up = edm[0][a][h][i][j];
            double weight = SpinP_switch ? up+edm[1][a][h][i][j] : 2.0*up;
            double dx = weight*matrix[1][a][h][i][j];
            double dy = weight*matrix[2][a][h][i][j];
            double dz = weight*matrix[3][a][h][i][j];
            if (stress){
              Add_Stress_Product(stress[range.id], -1.0, offset[0], offset[1], offset[2], dx, dy, dz);
            }
            else {
              force[0] -= 2.0*dx;
              force[1] -= 2.0*dy;
              force[2] -= 2.0*dz;
            }
          }
        }
      }
      if (!stress){
        fx[a] = force[0];
        fy[a] = force[1];
        fz[a] = force[2];
      }
      dtime(&end);
      time_per_atom[g] += end-begin;
    }
  }
}
