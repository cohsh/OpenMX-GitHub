/* Neutral-atom potential derivatives shared between Force and Stress. */
#include <stdio.h>
#include <string.h>
#include <limits.h>
#include <omp.h>
#include <stdint.h>
#include <stdlib.h>
#include <math.h>
#include "openmx_common.h"
#include "force_vna.h"
#include "openmx_profile.h"

enum { VNA_PANEL = 8 };
typedef struct {
  double **axis[3], **stress[9];
  int count;
  Type_DS_VNA (*panel)[VNA_PANEL];
} VNAGradient;

static void *allocate(size_t count, size_t size)
{
  void *p = calloc(count, size);
  if (!p){
    fprintf(stderr, "Cannot allocate VNA workspace.\n");
    abort();
  }
  return p;
}

static int projector_count(void)
{
  const int l = List_YOUSO[35]+1;
  return l*l*List_YOUSO[34];
}

static VNAGradient workspace(int tensor)
{
  VNAGradient work = {0};
  const size_t n = List_YOUSO[7];
  const int matrices = tensor ? 12 : 3;
  work.count = projector_count();
  work.panel = allocate(work.count, sizeof(*work.panel));
  double **rows = allocate(matrices*n, sizeof(*rows));
  double *values = allocate(matrices*n, n*sizeof(*values));
  for (int k=0; k<3; k++) work.axis[k] = rows+k*n;
  if (tensor)
    for (int k=0; k<9; k++) work.stress[k] = rows+(k+3)*n;
  for (size_t i=0; i<matrices*n; i++) rows[i] = values+i*n;
  return work;
}

static void release(VNAGradient work)
{
  free(work.axis[0][0]);
  free(work.axis[0]);
  free(work.panel);
}

/* The sign changes when the differentiated site is the projector
   center. The stress calculation also needs the displacement of the
   individual projector, so apply its weight before the next addition. */
static inline void add_term(VNAGradient work, int i, int j, int axis, double term,
                            double ***stress, const double *distance)
{
  work.axis[axis][i][j] += term;
  if (stress){
    for (int d=1; d<=3; d++) stress[3*axis+d-1][i][j] += term*distance[d];
  }
}

static void project(VNAGradient work, int a, int ah, int b, int bh,
                    int rows, int cols, int center, int transpose,
                    double ***stress, const double *distance)
{
  Type_DS_VNA **values = DS_VNA[0][b][bh];
  for (int first=0; first<cols; first+=VNA_PANEL){
    int width = cols-first < VNA_PANEL ? cols-first : VNA_PANEL;
    for (int j=0; j<width; j++){
      const Type_DS_VNA *v = values[first+j];
      for (int l=0; l<work.count; l++) work.panel[l][j] = v[l];
    }

    for (int i=0; i<rows; i++){
      const Type_DS_VNA *x = DS_VNA[1][a][ah][i];
      const Type_DS_VNA *y = DS_VNA[2][a][ah][i];
      const Type_DS_VNA *z = DS_VNA[3][a][ah][i];
      double sum[3][VNA_PANEL] = {{0.0}};
      /* Each lane has its own ordered projector sum. Products retain
         the precision of the stored overlaps before conversion to double. */
      for (int l=0; l<work.count; l++){
#pragma omp simd
        for (int j=0; j<VNA_PANEL; j++){
          Type_DS_VNA value = work.panel[l][j];
          sum[0][j] += x[l]*value;
          sum[1][j] += y[l]*value;
          sum[2][j] += z[l]*value;
        }
      }
      for (int j=0; j<width; j++){
        int m = transpose ? first+j : i;
        int n = transpose ? i : first+j;
        for (int d=0; d<3; d++)
          add_term(work, m, n, d, center ? -sum[d][j] : sum[d][j], stress, distance);
      }
    }
  }
}

static void gradient(VNAGradient work, int center, int atom, int h, int q, double ***stress)
{
  int g = M2G[atom];
  int left = natn[g][h], right = natn[g][q];
  int rows = Spe_Total_CNO[WhatSpecies[left]], cols = Spe_Total_CNO[WhatSpecies[right]];
  double cutoff = Spe_Atom_Cut1[WhatSpecies[left]] + Spe_Atom_Cut1[WhatSpecies[right]];
  double weight = dampingF(cutoff, Dis[left][RMI1[atom][h][q]]);
  double distance[4] = {0.0};
  size_t bytes = (size_t)cols*sizeof(double);
  for (int i=0; i<rows; i++){
    for (int d=0; d<3; d++) memset(work.axis[d][i], 0, bytes);
    if (stress)
      for (int k=0; k<9; k++) memset(stress[k][i], 0, bytes);
  }

  if (!center){
    /* Orbital endpoint. The caller always supplies the central orbital first. */
    int b = F_G2M[right];
    if (b>Matomnum) b = Matomnum+1;
    double *****two_center = Cnt_switch ? CntHVNA2 : HVNA2;
    for (int k=q==0 ? 1 : 0; k<=FNAN[g]; k++){
      if (stress){
        int other = natn[g][k], cell = ncn[g][k];
        for (int d=1; d<=3; d++) distance[d] = Gxyz[g][d]-Gxyz[other][d]-atv[cell][d];
      }
      if (!q){
        for (int i=0; i<rows; i++)
          for (int j=0; j<cols; j++)
            for (int d=0; d<3; d++)
              add_term(work, i, j, d, two_center[d+1][atom][k][i][j], stress, distance);
      }
      else {
        int overlap = RMI1[atom][q][k];
        if (overlap>=0) project(work, atom, k, b, overlap, rows, cols, 0, 0, stress, distance);
      }
    }
  }
  else if (h==q){
    if (h){
      double *****same = Cnt_switch ? CntHVNA3 : HVNA3;
      for (int d=0; d<3; d++)
        for (int i=0; i<rows; i++)
          for (int j=0; j<cols; j++)
            work.axis[d][i][j] = -same[d+1][atom][h][i][j];
    }
  }
  else if (!h){
    int b = F_G2M[right];
    int overlap = b<=Matomnum ? RMI1[atom][q][0] : RMI1[atom][0][q];
    project(work, b<=Matomnum ? b : Matomnum+1, overlap, atom, 0,
            cols, rows, 1, 1, NULL, NULL);
  }
  else {
    int slot = Matomnum+1;
    int u = RMI1[atom][0][h], v = RMI1[atom][0][q];
    project(work, slot, u, slot, v, rows, cols, 1, 0, NULL, NULL);
    if (q) project(work, slot, v, slot, u, cols, rows, 1, 1, NULL, NULL);
  }

  /* Retain the original two factors of radial damping for the tensor. */
  if (weight!=1.0){
    for (int d=0; d<3; d++){
      for (int i=0; i<rows; i++){
        for (int j=0; j<cols; j++){
          work.axis[d][i][j] *= weight;
          if (stress){
            for (int t=1; t<=3; t++)
              stress[3*d+t-1][i][j] = weight*(weight*stress[3*d+t-1][i][j]);
          }
        }
      }
    }
  }
  if ((h==0)==(q==0)) return;
  int neighbor = h ? h : q;
  double r = Dis[g][neighbor];
  if (r>=cutoff) return;
  double factor = deri_dampingF(cutoff, r)/weight;
  if (r<1.0e-10) r = 1.0e-10;
  for (int d=1; d<=3; d++){
    double u = Gxyz[left][d]+atv[ncn[g][h]][d];
    double v = Gxyz[right][d]+atv[ncn[g][q]][d];
    distance[d] = u-v;
  }
  for (int d=0; d<3; d++){
    double slope = factor*(h ? -distance[d+1] : distance[d+1])/r;
    for (int i=0; i<rows; i++){
      for (int j=0; j<cols; j++){
        double value = HVNA[atom][neighbor][h ? j : i][h ? i : j];
        add_term(work, i, j, d, value*slope, h ? NULL : stress, distance);
      }
    }
  }
}

/* The two-center and three-center contributions use the same spin
   weights. For a full pair list, both orientations occur explicitly. */
static void accumulate(VNAGradient work, double *****density, int center, int atom,
                       int h, int q, int full, double force[3], double *tensor)
{
  int g = M2G[atom], left = natn[g][h], right = natn[g][q];
  int a = F_G2M[left], pair = RMI1[atom][h][q];
  int rows = Spe_Total_CNO[WhatSpecies[left]], cols = Spe_Total_CNO[WhatSpecies[right]];
  double factor = (h==q || full) ? 1.0 : 2.0;
  if (!SpinP_switch) factor *= 2.0;

  gradient(work, center, atom, h, q, tensor ? work.stress : NULL);
  for (int i=0; i<rows; i++){
    for (int j=0; j<cols; j++){
      double up = density[0][a][pair][i][j];
      double down = SpinP_switch ? density[1][a][pair][i][j] : 0.0;
      double weight = factor*(up+down);
      for (int d=0; d<3; d++) force[d] += weight*work.axis[d][i][j];
      if (tensor){
        for (int k=0; k<9; k++){
          double v = work.stress[k][i][j];
          tensor[k] += SpinP_switch ? factor*(up*v + down*v) : weight*v;
        }
      }
    }
  }
}

static void prepare_force(void)
{
  if (Cnt_switch){
    for (int k=0; k<4; k++) Cont_Matrix2(DS_VNA[k], CntDS_VNA[k]);
    for (int k=1; k<4; k++) Cont_Matrix3(HVNA2[k], CntHVNA2[k]);
    for (int k=1; k<4; k++) Cont_Matrix4(HVNA3[k], CntHVNA3[k]);
  }
  Type_DS_VNA *****source = Cnt_switch ? CntDS_VNA : DS_VNA;
#pragma omp parallel for schedule(static)
  for (int a=1; a<=Matomnum; a++){
    int g = F_M2G[a], rows = Spe_Total_CNO[WhatSpecies[g]];
    for (int h=0; h<=FNAN[g]; h++){
      int species = WhatSpecies[natn[g][h]];
      for (int i=0; i<rows; i++){
        if (Cnt_switch)
          memcpy(DS_VNA[0][a][h][i], source[0][a][h][i], projector_count()*sizeof(Type_DS_VNA));
        int l = 0;
        for (int angular=0; angular<=List_YOUSO[35]; angular++){
          for (int radial=0; radial<List_YOUSO[34]; radial++){
            double energy = VNA_proj_ene[species][angular][radial];
            for (int m=0; m<=2*angular; m++, l++)
              for (int d=1; d<=3; d++)
                DS_VNA[d][a][h][i][l] = energy*source[d][a][h][i][l];
          }
        }
      }
    }
  }
}

/* A positive remote index selects exactly one received atom, including
   all its periodic images. Zero selects all locally owned endpoints. */
static void endpoints(double *****density, int remote, double (*stress)[9])
{
#pragma omp parallel
  {
    int thread = omp_get_thread_num(), team = omp_get_num_threads();
    int first = thread*Matomnum/team+1, last = (thread+1)*Matomnum/team;
    if (first<=last){
      VNAGradient work = workspace(stress!=NULL);
      for (int a=first; a<=last; a++){
        double begin, end, force[3] = {0.0};
        dtime(&begin);
        int g = M2G[a];
        for (int q=0; q<=FNAN[g]; q++){
          int b = F_G2M[natn[g][q]];
          if (remote ? b!=remote : b>Matomnum) continue;
          accumulate(work, density, 0, a, 0, q, 0, force, stress ? stress[thread] : NULL);
        }
        for (int d=0; d<3; d++) Gxyz[g][41+d] += force[d];
        dtime(&end);
        time_per_atom[g] += end-begin;
      }
      release(work);
    }
  }
}

static int block_count(int g)
{
  size_t size = (size_t)Spe_Total_NO[WhatSpecies[g]]*projector_count();
  if (size>INT_MAX/(FNAN[g]+1)) abort();
  return (int)size*(FNAN[g]+1);
}

static void transfer_endpoint(int atom, int g, Type_DS_VNA *data, int sending)
{
  int width = projector_count();
  int rows = Spe_Total_NO[WhatSpecies[g]];
  for (int h=0; h<=FNAN[g]; h++){
    for (int i=0; i<rows; i++){
      Type_DS_VNA *row = DS_VNA[0][atom][h][i];
      if (sending) memcpy(data, row, width*sizeof(*data));
      else memcpy(row, data, width*sizeof(*data));
      data += width;
    }
  }
}

static void remote_endpoints(double *****density, double (*stress)[9], int rank, int size)
{
  for (int n=0; ; n++){
    int active = 0;
    for (int step=0; step<size; step++){
      int to = (rank+step)%size, from = (rank-step+size)%size;
      int send = n<F_Snd_Num[to] ? block_count(Snd_GAN[to][n]) : 0;
      int recv = n<F_Rcv_Num[from] ? block_count(Rcv_GAN[from][n]) : 0;
      if (!send && !recv) continue;
      active = 1;
      Type_DS_VNA *data = allocate((size_t)send+recv, sizeof(*data));
      if (send) transfer_endpoint(Snd_MAN[to][n], Snd_GAN[to][n], data, 1);
      MPI_Sendrecv(data, send, MPI_Type_DS_VNA, send ? to : MPI_PROC_NULL, 999,
                   data+send, recv, MPI_Type_DS_VNA, recv ? from : MPI_PROC_NULL, 999,
                   mpi_comm_level1, MPI_STATUS_IGNORE);
      if (recv){
        transfer_endpoint(Matomnum+1, Rcv_GAN[from][n], data+send, 0);
        endpoints(density, F_TopMAN[from]+n, stress);
      }
      free(data);
    }
    if (!active) break;
  }
}

/* Each center consumes a group of incoming overlap blocks. Match by
   global atom, retaining the local neighbor index for each image. */
static int center_rows(int g)
{
  return Spe_Total_CNO[WhatSpecies[g]];
}

static void exchange_center(int g, int rank, int size, int *first)
{
  const int width = projector_count();
  for (int step=0; step<size; step++){
    int to = (rank+step)%size, from = (rank-step+size)%size;
    int head = first[to], target = Pro_Snd_GAtom[to][head];
    int end = head;
    size_t length = 0;
    while (target && Pro_Snd_GAtom[to][end]==target){
      int source = Pro_Snd_MAtom[to][end++];
      size_t block = (size_t)4*width*center_rows(F_M2G[source]);
      if (block>INT_MAX-length) abort();
      length += block;
    }
    if (step==0){
      if (target && target==g){
        for (int q=head; q<end; q++){
          int a = Pro_Snd_MAtom[to][q], h = Pro_Snd_LAtom[to][q];
          int slot = Pro_Snd_LAtom2[to][q];
          for (int d=0; d<4; d++)
            for (int i=0; i<center_rows(F_M2G[a]); i++)
              memcpy(DS_VNA[d][Matomnum+1][slot][i], DS_VNA[d][a][h][i],
                     width*sizeof(Type_DS_VNA));
        }
        first[to] = end;
      }
      continue;
    }

    int outgoing[] = {target, end-head, (int)length}, incoming[3];
    MPI_Sendrecv(outgoing, 3, MPI_INT, to, 999, incoming, 3, MPI_INT, from, 999,
                 mpi_comm_level1, MPI_STATUS_IGNORE);
    int receive = g && incoming[0]==g, send;
    MPI_Sendrecv(&receive, 1, MPI_INT, from, 999, &send, 1, MPI_INT, to, 999,
                 mpi_comm_level1, MPI_STATUS_IGNORE);
    if (!send && !receive) continue;
    int ns = send ? outgoing[1] : 0, nr = receive ? incoming[1] : 0;
    int ls = send ? outgoing[2] : 0, lr = receive ? incoming[2] : 0;
    int *indices = allocate((size_t)ns+nr, sizeof(*indices));
    Type_DS_VNA *data = allocate((size_t)ls+lr, sizeof(*data));
    int pos = 0;
    for (int q=head; q<head+ns; q++){
      int a = Pro_Snd_MAtom[to][q], h = Pro_Snd_LAtom[to][q];
      indices[q-head] = Pro_Snd_LAtom2[to][q];
      for (int d=0; d<4; d++){
        for (int i=0; i<center_rows(F_M2G[a]); i++){
          memcpy(data+pos, DS_VNA[d][a][h][i], width*sizeof(*data));
          pos += width;
        }
      }
    }
    first[to] += ns;
    int dest = send ? to : MPI_PROC_NULL, src = receive ? from : MPI_PROC_NULL;
    MPI_Sendrecv(indices, ns, MPI_INT, dest, 999, indices+ns, nr, MPI_INT, src, 999,
                 mpi_comm_level1, MPI_STATUS_IGNORE);
    MPI_Sendrecv(data, ls, MPI_Type_DS_VNA, dest, 999, data+ls, lr, MPI_Type_DS_VNA, src, 999,
                 mpi_comm_level1, MPI_STATUS_IGNORE);
    pos = 0;
    for (int q=0; q<nr; q++){
      int h = indices[ns+q];
      if (h<0 || h>FNAN[g]) abort();
      for (int d=0; d<4; d++){
        for (int i=0; i<center_rows(natn[g][h]); i++){
          if (pos>lr-width) abort();
          memcpy(DS_VNA[d][Matomnum+1][h][i], data+(size_t)ls+pos, width*sizeof(*data));
          pos += width;
        }
      }
    }
    if (pos!=lr) abort();
    free(data);
    free(indices);
  }
}

/* Preserve the original contiguous pair partition and thread order.
   A thread writes its partial force only after all its pairs are done. */
static void center_terms(int a, double *****density, double (*sums)[3])
{
  int g = M2G[a], full = Solver==5 || Solver==8 || Solver==11;
  size_t n = (size_t)FNAN[g]+1;
  if (n>SIZE_MAX/n) abort();
  int (*pairs)[2] = allocate(n*n, sizeof(*pairs));
  size_t count = 0;
  for (int h=0; h<=FNAN[g]; h++){
    for (int q=full ? 0 : h; q<=FNAN[g]; q++){
      if (RMI1[a][h][q]>=0){
        pairs[count][0] = h;
        pairs[count++][1] = q;
      }
    }
  }
  int threads;
#pragma omp parallel
  {
    int id = omp_get_thread_num(), team = omp_get_num_threads();
#pragma omp master
    threads = team;
    double sum[3] = {0.0};
    size_t begin = id*count/team, end = (id+1)*count/team;
    if (begin<end){
      VNAGradient work = workspace(0);
      for (size_t k=begin; k<end; k++)
        accumulate(work, density, 1, a, pairs[k][0], pairs[k][1], full, sum, NULL);
      release(work);
    }
    for (int d=0; d<3; d++) sums[id][d] = sum[d];
  }
  for (int d=0; d<3; d++){
    double sum = 0.0;
    for (int i=0; i<threads; i++) sum += sums[i][d];
    Gxyz[g][41+d] += sum;
  }
  free(pairs);
}

void VNA_Derivatives(double *****density, double *tensor)
{
  int rank, size, capacity = omp_get_max_threads();
  MPI_Comm_rank(mpi_comm_level1, &rank);
  MPI_Comm_size(mpi_comm_level1, &size);
  double (*stress)[9] = tensor ? allocate(capacity, sizeof(*stress)) : NULL;
  if (!tensor){
    for (int a=1; a<=Matomnum; a++)
      for (int d=0; d<3; d++) Gxyz[F_M2G[a]][41+d] = 0.0;
  }
  double start = OpenMX_StartTimer(0);
  /* Only Force applies projector energies. Stress consumes the current
     overlaps, including when orbitalOpt.Force.Skip suppresses Force. */
  if (!tensor){
    prepare_force();
    OpenMX_StopTimer(PROFILE_FORCE_VNA_PREPARE, start, 0);
  }

  MPI_Barrier(mpi_comm_level1);
  start = OpenMX_StartTimer(0);
  remote_endpoints(density, stress, rank, size);
  if (!tensor) OpenMX_StopTimer(PROFILE_FORCE_VNA_REMOTE, start, 0);
  start = OpenMX_StartTimer(0);
  endpoints(density, 0, stress);
  if (!tensor) OpenMX_StopTimer(PROFILE_FORCE_VNA_LOCAL, start, 0);

  if (tensor){
    double local[9] = {0.0};
    for (int i=0; i<capacity; i++)
      for (int k=0; k<9; k++) local[k] += stress[i][k];
    free(stress);
    MPI_Allreduce(local, tensor, 9, MPI_DOUBLE, MPI_SUM, mpi_comm_level1);
    return;
  }

  MPI_Barrier(mpi_comm_level1);
  int *first = allocate(size, sizeof(*first));
  double (*sums)[3] = allocate(capacity, sizeof(*sums));
  for (int a=1; a<=Max_Matomnum; a++){
    double begin, end;
    dtime(&begin);
    int g = a<=Matomnum ? M2G[a] : 0;
    start = OpenMX_StartTimer(0);
    exchange_center(g, rank, size, first);
    OpenMX_StopTimer(PROFILE_FORCE_VNA_EXCHANGE, start, 0);
    if (!g) continue;
    start = OpenMX_StartTimer(0);
    center_terms(a, density, sums);
    OpenMX_StopTimer(PROFILE_FORCE_VNA_CENTER, start, 0);
    dtime(&end);
    time_per_atom[g] += end-begin;
  }
  free(sums);
  free(first);

  for (int a=1; a<=Matomnum; a++){
    int g = M2G[a];
    if (level_stdout>=2){
      printf("<Force>  force(4B) myid=%2d  Mc_AN=%2d Gc_AN=%2d", rank, a, g);
      for (int d=0; d<3; d++) printf("  %*.12f", 15, Gxyz[g][41+d]);
      printf("\n");
      fflush(stdout);
    }
    for (int d=0; d<3; d++) Gxyz[g][17+d] += Gxyz[g][41+d];
  }
}
