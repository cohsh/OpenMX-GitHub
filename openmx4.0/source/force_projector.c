/* Atomic and strain derivatives of the projector terms in Force and Stress. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <limits.h>
#include <string.h>
#include <omp.h>
#include "openmx_common.h"
#include "force_projector.h"
#include "neighbor_pairs.h"
#include "force_vna.h"
#include "force_spin.h"
#include "openmx_profile.h"

typedef struct {
  ProjectorKind kind;
  ForceDensity density;
  StressPart *stress;
  int spinor;
  double *serial_stress;
  int forces;
  double (*partial)[3];
  int full;
  double (*centers)[3];
} ProjectorTask;

typedef struct {
  VNAGradient neutral;
  SpinOrbitalBlock axis[3];
  dcomplex *****stress;
} ProjectorWork;

typedef struct {
  int atom, neighbor;
} Block;

static int orbitals(int g)
{
  return Spe_Total_CNO[WhatSpecies[g]];
}

static size_t element_size(ProjectorKind kind)
{
  return kind==NEUTRAL_PROJECTOR ? sizeof(Type_DS_VNA) : sizeof(double);
}

static MPI_Datatype element_type(ProjectorKind kind)
{
  return kind==NEUTRAL_PROJECTOR ? MPI_Type_DS_VNA : MPI_DOUBLE;
}

static void *overlap_row(ProjectorSource blocks, Block b, int spin, int d, int i)
{
  if (blocks.kind==NEUTRAL_PROJECTOR) return blocks.neutral[d][b.atom][b.neighbor][i];
  if (blocks.kind==CORE_PROJECTOR) return OLP_CH[d][b.atom][b.neighbor][i];
  return blocks.nonlocal[spin][d][b.atom][b.neighbor][i];
}

/* Endpoint messages contain values only. Center messages also carry
   all three derivatives. A missing source or destination selects the
   contiguous buffer. Omitting both counts elements without copying. */
static int transfer(ProjectorSource blocks, int source, int target, int center,
                    const Block *src, const Block *dst, unsigned char *data, int pos)
{
  ProjectorKind kind = blocks.kind;
  int species = WhatSpecies[target];
  int rows = center || (kind==CORE_PROJECTOR && !blocks.primitive) ? orbitals(source) : Spe_Total_NO[WhatSpecies[source]];
  int width = kind==NEUTRAL_PROJECTOR ? VNA_Projectors()
            : kind==CORE_PROJECTOR ? (blocks.primitive ? Spe_Total_NO[species] : orbitals(target))
            : Spe_Total_VPS_Pro[species];
  int channels = kind==NONLOCAL_PROJECTOR ? VPS_j_dependency[species]+1 : 1;
  int derivatives = center ? 4 : 1;
  if (!width) return pos;
  if (width<0 || rows<=0 || channels<1 || channels>2 ||
      rows>(INT_MAX-pos)/width/channels/derivatives) abort();
  if (!src && !dst) return pos+rows*width*channels*derivatives;
  size_t bytes = element_size(kind);
  for (int s=0; s<channels; s++){
    for (int d=0; d<derivatives; d++){
      for (int i=0; i<rows; i++){
        const void *in = src ? overlap_row(blocks, *src, s, d, i) : data+pos*bytes;
        void *out = dst ? overlap_row(blocks, *dst, s, d, i) : data+pos*bytes;
        memcpy(out, in, width*bytes);
        pos += width;
      }
    }
  }
  return pos;
}

static int endpoint_blocks(ProjectorSource blocks, int global, int atom, unsigned char *data, int packing)
{
  int pos = 0;
  for (int h=0; h<=FNAN[global]; h++){
    Block block = {atom,h};
    pos = transfer(blocks, global, natn[global][h], 0, data && packing ? &block : NULL,
                   data && !packing ? &block : NULL, data, pos);
  }
  return pos;
}

/* Match by global center and keep the local neighbor index for each
   periodic image. No floating-point conversion of indices is needed. */
static void exchange_center(ProjectorKind kind, int g, int rank, int size, int *first)
{
  ProjectorSource blocks = {kind,DS_VNA,DS_NL,0};
  for (int step=0; step<size; step++){
    int to = (rank+step)%size, from = (rank-step+size)%size;
    int head = first[to], target = Pro_Snd_GAtom[to][head];
    int end = head, length = 0;
    while (target && Pro_Snd_GAtom[to][end]==target){
      int a = Pro_Snd_MAtom[to][end++];
      length = transfer(blocks, F_M2G[a], target, 1, NULL, NULL, NULL, length);
    }
    if (step==0){
      if (target && target==g){
        for (int q=head; q<end; q++){
          Block src = {Pro_Snd_MAtom[to][q], Pro_Snd_LAtom[to][q]};
          Block dst = {Matomnum+1, Pro_Snd_LAtom2[to][q]};
          transfer(blocks, F_M2G[src.atom], target, 1, &src, &dst, NULL, 0);
        }
        first[to] = end;
      }
      continue;
    }

    int outgoing[] = {target, end-head, length}, incoming[3];
    MPI_Sendrecv(outgoing, 3, MPI_INT, to, 999, incoming, 3, MPI_INT, from, 999,
                 mpi_comm_level1, MPI_STATUS_IGNORE);
    int receive = g && incoming[0]==g, send;
    MPI_Sendrecv(&receive, 1, MPI_INT, from, 999, &send, 1, MPI_INT, to, 999,
                 mpi_comm_level1, MPI_STATUS_IGNORE);
    if (!send && !receive) continue;
    int ns = send ? outgoing[1] : 0, nr = receive ? incoming[1] : 0;
    int ls = send ? outgoing[2] : 0, lr = receive ? incoming[2] : 0;
    int *indices = Force_Buffer((size_t)ns+nr, sizeof(*indices), 0);
    const size_t bytes = element_size(kind);
    unsigned char *data = Force_Buffer((size_t)ls+lr+1, bytes, 0);
    int pos = 0;
    for (int q=head; q<head+ns; q++){
      Block src = {Pro_Snd_MAtom[to][q], Pro_Snd_LAtom[to][q]};
      indices[q-head] = Pro_Snd_LAtom2[to][q];
      pos = transfer(blocks, F_M2G[src.atom], target, 1, &src, NULL, data, pos);
    }
    first[to] += ns;
    int dest = send ? to : MPI_PROC_NULL, src = receive ? from : MPI_PROC_NULL;
    MPI_Sendrecv(indices, ns, MPI_INT, dest, 999, indices+ns, nr, MPI_INT, src, 999,
                 mpi_comm_level1, MPI_STATUS_IGNORE);
    MPI_Datatype type = element_type(kind);
    MPI_Sendrecv(data, ls, type, dest, 999, data+ls*bytes, lr, type, src, 999,
                 mpi_comm_level1, MPI_STATUS_IGNORE);
    pos = 0;
    for (int q=0; q<nr; q++){
      int h = indices[ns+q];
      if (h<0 || h>FNAN[g]) abort();
      Block dst = {Matomnum+1, h};
      if (transfer(blocks, natn[g][h], g, 1, NULL, NULL, NULL, pos)>lr) abort();
      pos = transfer(blocks, natn[g][h], g, 1, NULL, &dst, data+ls*bytes, pos);
    }
    if (pos!=lr) abort();
    free(data);
    free(indices);
  }
}

/* Spin, Cartesian pair and orbital indices share one contiguous block. */
static dcomplex *****stress_block(void)
{
  dcomplex *****spin = Force_Buffer(3, sizeof(*spin), 0);
  dcomplex ****first = Force_Buffer(12, sizeof(*first), 0);
  SpinOrbitalBlock second = Spin_Orbitals(48);
  for (int s=0; s<3; s++) spin[s] = first+4*s;
  for (int i=0; i<12; i++) first[i] = second+4*i;
  return spin;
}

static void free_stress_block(dcomplex *****spin)
{
  Free_Spin_Orbitals(spin[0][0]);
  free(spin[0]);
  free(spin);
}

static ProjectorWork workspace(ProjectorTask task)
{
  ProjectorWork w = {0};
  if (task.kind==NEUTRAL_PROJECTOR) w.neutral = VNA_Workspace(task.stress!=NULL);
  else {
    Allocate_Gradient(w.axis, w.axis+1, w.axis+2);
    if (task.stress) w.stress = stress_block();
  }
  return w;
}

static void release(ProjectorWork w)
{
  if (w.axis[0]) Free_Spin_Orbitals(w.axis[0]);
  else VNA_Release(w.neutral);
  if (w.stress) free_stress_block(w.stress);
}

/* Each channel is contiguous in angular momentum. Both diagonal
   spins have the same scalar contribution. Sum the two j channels
   in projector order, including when the second endpoint is active. */
static inline void spin_product(dcomplex sum[3][3], int species, double sign,
                                Block a, Block b, int i, int j, int reverse)
{
  int offset = 0;
  for (int p=0; p<Spe_Num_RVPS[species]; p++){
    int l = Spe_VPS_List[species][p+1], count = 2*l+1;
    double ep = sign*Spe_VNLE[0][species][p], em = sign*Spe_VNLE[1][species][p];
    double wp = ((double)(l+1)/count)*ep, wm = ((double)l/count)*em;
    double phase = reverse ? -1.0 : 1.0;
    const double *vp = DS_NL[0][0][b.atom][b.neighbor][j]+offset;
    const double *vm = DS_NL[1][0][b.atom][b.neighbor][j]+offset;
    for (int d=0; d<3; d++){
      const double *dp = DS_NL[0][d+1][a.atom][a.neighbor][i]+offset;
      const double *dm = DS_NL[1][d+1][a.atom][a.neighbor][i]+offset;
      if (l){
        spin_angular(sum, d, l, ep, phase, dp, vp, SpinP_switch==3);
        spin_angular(sum, d, l, em, -phase, dm, vm, SpinP_switch==3);
      }
      double value = sum[0][d].r;
      for (int m=0; m<count; m++){
        value += wp*dp[m]*vp[m];
        value += wm*dm[m]*vm[m];
      }
      sum[0][d].r = sum[1][d].r = value;
    }
    offset += count;
  }
}

static inline void scalar_product(dcomplex sum[3][3], int species, double sign,
                                  Block a, Block b, int i, int j, int reverse)
{
  const double *values = DS_NL[0][0][b.atom][b.neighbor][j];
  const double *x = DS_NL[0][1][a.atom][a.neighbor][i];
  const double *y = DS_NL[0][2][a.atom][a.neighbor][i];
  const double *z = DS_NL[0][3][a.atom][a.neighbor][i];
  double dx = 0.0, dy = 0.0, dz = 0.0;
  int l = 0;
  for (int p=0; p<Spe_Num_RVPS[species]; p++){
    const double energy = sign*Spe_VNLE[0][species][p];
    int end = l+2*Spe_VPS_List[species][p+1]+1;
    for (; l<end; l++){
      if (reverse){
        double value = energy*values[l];
        dx += value*x[l];
        dy += value*y[l];
        dz += value*z[l];
      }
      else {
        dx += energy*x[l]*values[l];
        dy += energy*y[l]*values[l];
        dz += energy*z[l]*values[l];
      }
    }
  }
  for (int s=0; s<2; s++){
    sum[s][0].r += dx;
    sum[s][1].r += dy;
    sum[s][2].r += dz;
  }
}

/* The diagonal spin blocks of the scalar on-site term need the
   transpose after all projector centers have contributed. */
static void symmetrize(ProjectorWork *w, int rows)
{
  for (int i=0; i<rows; i++){
    for (int j=i; j<rows; j++){
      for (int d=0; d<3; d++){
        SpinOrbitalBlock axis = w->axis[d];
        double value = axis[0][i][j].r + axis[0][j][i].r;
        for (int s=0; s<2; s++){
          axis[s][i][j].r = axis[s][j][i].r = value;
          if (!w->stress) continue;
          for (int t=1; t<=3; t++){
            dcomplex **a = w->stress[s][d+1][t];
            double v = a[i][j].r + a[j][i].r;
            a[i][j].r = a[j][i].r = v;
          }
        }
      }
    }
  }
}

static void nonlocal_product(ProjectorWork *w, int rows, int cols, int species,
                             Block a, Block b, int center, int reverse, int both,
                             const double *offset, int assign)
{
  const int relativistic = VPS_j_dependency[species];
  const double sign = center ? -1.0 : 1.0;
  for (int i=0; i<rows; i++){
    for (int j=0; j<cols; j++){
      dcomplex sum[3][3] = {0};
      if (relativistic){
        if (!reverse) spin_product(sum, species, sign, a, b, i, j, 0);
        if (reverse || both) spin_product(sum, species, sign, b, a, j, i, 1);
      }
      else {
        if (!reverse) scalar_product(sum, species, sign, a, b, i, j, 0);
        if (reverse || both) scalar_product(sum, species, sign, b, a, j, i, 1);
      }

      for (int s=0; s<3; s++){
        for (int d=0; d<3; d++){
          dcomplex *v = &w->axis[d][s][i][j];
          if (assign) *v = sum[s][d];
          else {
            v->r += sum[s][d].r;
            v->i += sum[s][d].i;
          }
          /* Input_std permits stress only for scalar and collinear spins.
             SetPara_DFT averages j-dependent potentials in these cases. */
          if (offset && s<2)
            for (int t=1; t<=3; t++)
              w->stress[s][d+1][t][i][j].r += sum[s][d].r*offset[t-1];
        }
      }
    }
  }
}

static int endpoint_slot(int g)
{
  int a = F_G2M[g];
  return a<=Matomnum ? a : Matomnum+1;
}

static void nonlocal_gradient(ProjectorWork *w, int center, int atom, int h, int q,
                              int rows, int cols)
{
  int g = M2G[atom], left = natn[g][h], right = natn[g][q];
  int species = WhatSpecies[g];
  int slot = Matomnum+1;
  double cutoff = Spe_Atom_Cut1[WhatSpecies[left]]+Spe_Atom_Cut1[WhatSpecies[right]];
  double weight = dampingF(cutoff, Dis[left][RMI1[atom][h][q]]);

  if (!center || !h){
    /* With a nonzero first neighbor the center product overwrites all
       active entries, including both parts of the off-diagonal spin. */
    for (int d=0; d<3; d++)
      for (int s=0; s<3; s++)
        for (int i=0; i<rows; i++)
          memset(w->axis[d][s][i], 0, (size_t)cols*sizeof(dcomplex));
    if (w->stress)
      for (int s=0; s<2; s++)
        for (int d=1; d<=3; d++)
          for (int t=1; t<=3; t++)
            for (int i=0; i<rows; i++)
              memset(w->stress[s][d][t][i], 0, (size_t)cols*sizeof(dcomplex));
  }

  /* With spin-orbit coupling, individual centers may still be scalar.
     Complete both on-site derivatives per center before adding them. */
  int onsite = !h && !q;
  if (!center){
    for (int k=0; k<=FNAN[g]; k++){
      int other = natn[g][k], channel = WhatSpecies[other];
      int overlap = RMI1[atom][h ? h : q][k];
      if (overlap<0) continue;
      double distance[3];
      if (w->stress) Neighbor_Offset(g, k, distance);
      Block a = h ? (Block){endpoint_slot(left), overlap} : (Block){atom, k};
      Block b = h ? (Block){F_G2M[right], k} : (Block){endpoint_slot(right), overlap};
      nonlocal_product(w, rows, cols, channel, a, b, 0, h!=0, onsite && SO_switch,
                       w->stress ? distance : NULL, 0);
    }
    if (onsite && !SO_switch) symmetrize(w, rows);
  }
  else if (h){
    Block a = {slot, RMI1[atom][0][h]}, b = {slot, RMI1[atom][0][q]};
    nonlocal_product(w, rows, cols, species, a, b, 1, 0, 0, NULL, 1);
    if (q) nonlocal_product(w, rows, cols, species, a, b, 1, 1, 0, NULL, 0);
  }
  else if (!onsite || VPS_j_dependency[species]){
    int b = endpoint_slot(right);
    int neighbor = b==slot ? RMI1[atom][0][q] : RMI1[atom][q][0];
    nonlocal_product(w, rows, cols, species, (Block){atom, 0}, (Block){b, neighbor},
                     1, 1, 0, NULL, 1);
  }

  if (weight!=1.0){
    for (int s=0; s<3; s++){
      for (int d=0; d<3; d++){
        for (int i=0; i<rows; i++){
          for (int j=0; j<cols; j++){
            dcomplex *value = &w->axis[d][s][i][j];
            value->r *= weight;
            value->i *= weight;
            if (w->stress && s<2)
              for (int t=1; t<=3; t++) w->stress[s][d+1][t][i][j].r *= weight;
          }
        }
      }
    }
  }
  double distance[4], slope[3];
  int neighbor = Damping_Gradient(g, h, q, cutoff, weight, distance, slope);
  if (!neighbor) return;
  int spins = SpinP_switch==3 ? 3 : SpinP_switch+1;
  Add_Projector_Gradient(atom, h, neighbor, spins, rows, cols, slope[0], slope[1], slope[2],
                         w->axis[0], w->axis[1], w->axis[2], w->stress, distance+1);
}

static void accumulate(ProjectorTask task, ProjectorWork *w, int center,
                       int atom, int h, int q, int full, double force[3], double *tensor)
{
  int g = M2G[atom], left = natn[g][h], right = natn[g][q];
  int a = F_G2M[left], pair = RMI1[atom][h][q];
  int rows = orbitals(left), cols = orbitals(right);
  if (task.kind==NEUTRAL_PROJECTOR)
    VNA_Gradient(w->neutral, center, atom, h, q, tensor ? w->neutral.stress : NULL);
  else if (task.kind==CORE_PROJECTOR)
    Core_Gradient(center, atom, h, q, OLP_CH, w->axis[0], w->axis[1], w->axis[2]);
  else nonlocal_gradient(w, center, atom, h, q, rows, cols);

  double *****dm = task.density.real;
  double factor = Pair_Multiplicity(h, q, full);
  for (int i=0; i<rows; i++){
    for (int j=0; j<cols; j++){
      ProjectorPopulation pop = Projector_Population(dm,a,pair,i,j,factor);
      if (task.kind==NEUTRAL_PROJECTOR){
        double weight = pop.weight;
        for (int d=0; d<3; d++) force[d] += weight*w->neutral.axis[d][i][j];
        if (tensor){
          for (int k=0; k<9; k++){
            double value = w->neutral.stress[k][i][j];
            tensor[k] += SpinP_switch ? factor*(pop.up*value+pop.down*value) : weight*value;
          }
        }
        continue;
      }
      for (int d=0; d<3; d++){
        SpinOrbitalBlock axis = w->axis[d];
        force[d] += Spin_Trace(task.density, a, pair, i, j, task.spinor, factor,
                               axis[0][i][j], axis[1][i][j], axis[2][i][j]);
        if (tensor){
          for (int t=1; t<=3; t++){
            double u = w->stress[0][d+1][t][i][j].r;
            double v = w->stress[1][d+1][t][i][j].r;
            tensor[3*d+t-1] += SpinP_switch ? factor*(pop.up*u+pop.down*v) : factor*pop.up*u;
          }
        }
      }
    }
  }
}

/* A positive remote index selects one received atom, including all
   its periodic images. Zero selects the locally owned endpoints. */
static void endpoints(void *context, int remote)
{
  ProjectorTask task = *(ProjectorTask *)context;
  int serial = remote && task.kind!=NEUTRAL_PROJECTOR;
  int workers = 0;
#pragma omp parallel if(!serial)
  {
    ForceRange range = Force_Range(Matomnum);
    int first = (int)range.begin+1, last = (int)range.end;
    int team = omp_get_num_threads();
    int split = task.kind==NEUTRAL_PROJECTOR && Matomnum>0 && team>Matomnum;
    if (split){
      /* Assign a team to each atom, including irregular team sizes. */
      first = last = 1+range.id%Matomnum;
      if (range.id==0) workers = team;
    }
    double *tensor = task.stress ? (serial ? task.serial_stress : task.stress[range.id]) : NULL;
    if (first<=last){
      ProjectorWork w = workspace(task);
      if (task.centers && !remote){
        w.neutral.density = task.density.real;
        w.neutral.centers = task.centers+range.id*((size_t)Matomnum+1);
      }
      for (int a=first; a<=last; a++){
        double begin, force[3] = {0.0};
        dtime(&begin);
        int g = M2G[a];
        int lower = 0, upper = FNAN[g]+1;
        if (split){
          size_t lane = range.id/Matomnum, lanes = 1+(team-a)/Matomnum;
          lower = lane*upper/lanes;
          upper = (lane+1)*upper/lanes;
        }
        for (int q=lower; q<upper; q++){
          int b = F_G2M[natn[g][q]];
          if (remote ? b!=remote : b>Matomnum) continue;
          accumulate(task, &w, 0, a, 0, q, 0, force, tensor);
          if (task.spinor && q) accumulate(task, &w, 0, a, q, 0, 0, force, tensor);
        }
        if (task.forces){
          if (split) memcpy(task.partial[range.id],force,sizeof(force));
          else for (int d=0; d<3; d++) Gxyz[g][41+d] += force[d];
        }
        Finish_Pair_Time(g,begin);
      }
      release(w);
    }
  }
  /* Reduce contiguous neighbor intervals in increasing order. */
  if (task.forces){
    for (int id=0; id<workers; id++){
      int g = M2G[1+id%Matomnum];
      for (int d=0; d<3; d++) Gxyz[g][41+d] += task.partial[id][d];
    }
  }
}

static void exchange_endpoints(ProjectorSource blocks, int rank, int size,
                        void (*consume)(void *, int), void *context)
{
  ProjectorKind kind = blocks.kind;
  const size_t bytes = element_size(kind);
  MPI_Datatype type = element_type(kind);
  for (int n=0; ; n++){
    int active = 0;
    for (int step=1; step<size; step++){
      int to = (rank+step)%size, from = (rank-step+size)%size;
      int send = n<F_Snd_Num[to], recv = n<F_Rcv_Num[from];
      if (!send && !recv) continue;
      active = 1;
      int source = send ? Snd_GAN[to][n] : 0;
      int target = recv ? Rcv_GAN[from][n] : 0;
      int ns = send ? endpoint_blocks(blocks, source, 0, NULL, 1) : 0;
      int nr = recv ? endpoint_blocks(blocks, target, 0, NULL, 0) : 0;
      unsigned char *data = Force_Buffer((size_t)ns+nr+1, bytes, 0);
      if (send) endpoint_blocks(blocks, source, Snd_MAN[to][n], data, 1);
      MPI_Status status;
      MPI_Sendrecv(data, ns, type, send ? to : MPI_PROC_NULL, 999,
                   data+ns*bytes, nr, type, recv ? from : MPI_PROC_NULL, 999,
                   mpi_comm_level1, &status);
      if (recv){
        int count;
        MPI_Get_count(&status, type, &count);
        if (count!=nr) abort();
        endpoint_blocks(blocks, target, Matomnum+1, data+ns*bytes, 0);
        consume(context, F_TopMAN[from]+n);
      }
      free(data);
    }
    if (!active) break;
  }
}

/* Each directed pair owns one block, including distinct periodic images.
   Only the separable neutral term has an independent on-site integral. */
static void matrix_blocks(void *context, int remote)
{
  const ProjectorMatrix *matrix = context;
  ProjectorSource source = matrix->source;
  int neutral = source.kind==NEUTRAL_PROJECTOR;
  int core = source.kind==CORE_PROJECTOR;
#pragma omp parallel
  {
    ForceRange range = Force_Range(matrix->count);
    VNAPanel *panel = NULL;
    SpinOrbitalBlock sum = NULL;
    int a, j;
    while (Next_Neighbor_Pair(&range,matrix->atoms,matrix->neighbors,&a,&j,NULL)){
      if (neutral && !j) continue;
      int g = M2G[a], other = natn[g][j], b = F_G2M[other];
      if (remote ? b!=remote : b>Matomnum) continue;
      if (remote) b = Matomnum+1;
      double begin;
      dtime(&begin);
      int left = WhatSpecies[g], right = WhatSpecies[other];
      int rows = Spe_Total_NO[left], cols = Spe_Total_NO[right];
      double **block = matrix->real[0][a][j];
      if (neutral){
        if (!panel) panel = Force_Zeros(VNA_Projectors(),sizeof(*panel));
        for (int i=0; i<rows; i++) memset(block[i],0,cols*sizeof(double));
      }
      else{
        if (!sum) sum = Spin_Orbitals(3);
        for (int s=0; s<3; s++)
          for (int i=0; i<rows; i++) memset(sum[s][i],0,cols*sizeof(dcomplex));
      }
      for (int k=0; k<=FNAN[g]; k++){
        int overlap = RMI1[a][j][k];
        if (overlap<0) continue;
        int species = WhatSpecies[natn[g][k]];
        if (neutral)
          VNA_Add(block,rows,cols,species,source.neutral[0][a][k],
                  source.neutral[0][b][overlap],panel);
        else
          matrix->multiply(a,b,k,overlap,left,right,species,sum);
      }
      double weight = dampingF(Spe_Atom_Cut1[left]+Spe_Atom_Cut1[right],Dis[g][j]);
      if (neutral){
        for (int i=0; i<rows; i++)
          for (int n=0; n<cols; n++) block[i][n] *= weight;
      }
      else{
        double flag = core ? F_CH_flag : F_NL_flag;
        for (int s=0; s<List_YOUSO[5]; s++){
          for (int i=0; i<rows; i++){
            for (int n=0; n<cols; n++){
              matrix->real[s][a][j][i][n] = weight*sum[s][i][n].r*flag;
              if (SO_switch==1){
                double value = weight*sum[s][i][n].i*flag;
                if (core){
                  iHCH[s][a][j][i][n] = value;
                  iHNL[s][a][j][i][n] += value;
                }
                else{
                  iHNL[s][a][j][i][n] = value;
                  iHNL0[s][a][j][i][n] = value;
                }
              }
            }
          }
        }
      }
      Finish_Pair_Time(g,begin);
    }
    free(panel);
    if (sum) Free_Spin_Orbitals(sum);
  }
}

void Assemble_Projector_Matrix(ProjectorMatrix matrix, int rank, int size,
                               double *remote, double *local)
{
  double begin,end;
  MPI_Barrier(mpi_comm_level1);
  if (remote) dtime(&begin);
  exchange_endpoints(matrix.source,rank,size,matrix_blocks,&matrix);
  if (remote){
    dtime(&end);
    *remote = end-begin;
  }
  if (matrix.source.kind!=NEUTRAL_PROJECTOR) MPI_Barrier(mpi_comm_level1);
  if (local) dtime(&begin);
  matrix_blocks(&matrix,0);
  if (local){
    dtime(&end);
    *local = end-begin;
  }
}

void Finish_Spin_Projector(ProjectorMatrix matrix, int rank, int size,
                           int timed, double *remote, double *local)
{
  Assemble_Projector_Matrix(matrix,rank,size,timed ? remote : NULL,timed ? local : NULL);
  free(matrix.atoms);
  free(matrix.neighbors);
}

/* Preserve the contiguous pair partition and the ordering of the
   thread sums. Publish each partial force once, outside the pair loop. */
static void center_terms(ProjectorTask task, int a, double (*sums)[3])
{
  int g = M2G[a], full = task.full;
  size_t n = (size_t)FNAN[g]+1;
  if (n>SIZE_MAX/(n+1)) abort();
  size_t limit = full ? n*n : n*(n+1)/2;
  int (*pairs)[2] = Force_Buffer(limit, sizeof(*pairs), 0);
  size_t count = 0;
  for (int h=0; h<=FNAN[g]; h++){
    for (int q=full ? 0 : h; q<=FNAN[g]; q++){
      if (RMI1[a][h][q]>=0){
        if (task.centers && VNA_Reusable(a,h,q)) continue;
        pairs[count][0] = h;
        pairs[count++][1] = q;
      }
    }
  }
  int threads;
#pragma omp parallel
  {
    ForceRange range = Force_Range(count);
#pragma omp master
    threads = omp_get_num_threads();
    double sum[3] = {0.0};
    if (range.begin<range.end){
      ProjectorWork w = workspace(task);
      for (size_t k=range.begin; k<range.end; k++)
        accumulate(task, &w, 1, a, pairs[k][0], pairs[k][1], full, sum, NULL);
      release(w);
    }
    for (int d=0; d<3; d++) sums[range.id][d] = sum[d];
  }
  for (int d=0; d<3; d++){
    double sum = 0.0;
    for (int i=0; i<threads; i++) sum += sums[i][d];
    Gxyz[g][41+d] += sum;
  }
  free(pairs);
}

static void derivatives(ProjectorKind kind, ForceDensity density, int forces, double *tensor)
{
  if (forces){
    for (int a=1; a<=Matomnum; a++)
      for (int d=0; d<3; d++) Gxyz[F_M2G[a]][41+d] = 0.0;
  }

  /* Apply the term selection before either local or remote contributions. */
  if ((kind==NONLOCAL_PROJECTOR && !F_NL_flag) || (kind==CORE_PROJECTOR && !F_CH_flag)){
    if (tensor) memset(tensor, 0, 9*sizeof(*tensor));
    return;
  }

  int rank, size, capacity = omp_get_max_threads();
  MPI_Comm_rank(mpi_comm_level1, &rank);
  MPI_Comm_size(mpi_comm_level1, &size);
  int spinor = kind!=NEUTRAL_PROJECTOR && SpinP_switch==3 && density.imag!=NULL;
  if (kind==CORE_PROJECTOR && !VPS_j_dependency[WhatSpecies[Core_Hole_Atom]]) spinor = 0;
  double local[9] = {0.0};
  double (*sums)[3] = forces ? Force_Buffer(capacity, sizeof(*sums), 0) : NULL;
  int full = spinor || Solver==5 || Solver==8 || Solver==11;
  int neutral_force = kind==NEUTRAL_PROJECTOR && forces;
  /* Only triangular sums can use the same density for both derivatives. */
  size_t stride = (size_t)Matomnum+1;
  double (*centers)[3] = neutral_force && !full ? Force_Zeros(capacity*stride, sizeof(*centers)) : NULL;
  ProjectorTask task = {kind, density, tensor ? Thread_Stress(capacity) : NULL,
                        spinor, local, forces, sums, full, centers};
  double start = OpenMX_StartTimer(0);
  /* Only the force calculation weights the neutral-atom overlaps. */
  if (neutral_force) VNA_Prepare();
  if (kind==NONLOCAL_PROJECTOR && Cnt_switch){
    for (int s=0; s<=SO_switch; s++)
      for (int d=0; d<4; d++) Cont_Matrix1(DS_NL[s][d], CntDS_NL[s][d]);
  }
  if (neutral_force) OpenMX_StopTimer(PROFILE_FORCE_VNA_PREPARE, start, 0);

  MPI_Barrier(mpi_comm_level1);
  start = OpenMX_StartTimer(0);
  exchange_endpoints((ProjectorSource){kind,DS_VNA,DS_NL,0}, rank, size, endpoints, &task);
  if (neutral_force) OpenMX_StopTimer(PROFILE_FORCE_VNA_REMOTE, start, 0);
  start = OpenMX_StartTimer(0);
  endpoints(&task, 0);
  if (centers){
    for (int t=0; t<capacity; t++)
      for (int a=1; a<=Matomnum; a++)
        for (int d=0; d<3; d++) Gxyz[M2G[a]][41+d] += centers[t*stride+a][d];
  }
  if (neutral_force) OpenMX_StopTimer(PROFILE_FORCE_VNA_LOCAL, start, 0);

  if (tensor){
    Sum_Thread_Stress(task.stress, capacity, 1.0, local);
    free(task.stress);
    MPI_Allreduce(local, tensor, 9, MPI_DOUBLE, MPI_SUM, mpi_comm_level1);
    if (!forces) return;
    task.stress = NULL;
  }

  MPI_Barrier(mpi_comm_level1);
  int *first = Force_Zeros(size, sizeof(*first));
  for (int a=1; a<=Max_Matomnum; a++){
    double begin, end;
    dtime(&begin);
    int g = a<=Matomnum ? M2G[a] : 0;
    start = OpenMX_StartTimer(0);
    exchange_center(kind, g, rank, size, first);
    if (neutral_force) OpenMX_StopTimer(PROFILE_FORCE_VNA_EXCHANGE, start, 0);
    if (!g) continue;
    start = OpenMX_StartTimer(0);
    center_terms(task, a, sums);
    if (neutral_force) OpenMX_StopTimer(PROFILE_FORCE_VNA_CENTER, start, 0);
    dtime(&end);
    time_per_atom[g] += end-begin;
  }
  free(sums);
  free(centers);
  free(first);

  for (int a=1; a<=Matomnum; a++){
    int g = M2G[a];
    const char *label = kind==NEUTRAL_PROJECTOR ? "4B" : kind==CORE_PROJECTOR ? "HCH" : "HNL";
    Report_Force_Term(label, rank, a, Gxyz[g][41], Gxyz[g][42], Gxyz[g][43]);
    for (int d=0; d<3; d++) Gxyz[g][17+d] += Gxyz[g][41+d];
  }
}

void Projector_Derivatives(ProjectorKind kind, ForceDensity density, double *tensor)
{
  derivatives(kind,density,tensor==NULL,tensor);
}

void Neutral_Force(ForceDensity density, double *tensor)
{
  derivatives(NEUTRAL_PROJECTOR,density,1,tensor);
}
