/* Matrix elements and derivatives of the separable neutral-atom potential.
   Both are sums over projector centers. All orbitals around a center
   share a matrix product, so no overlaps travel between ranks. */
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <omp.h>
#include "openmx_common.h"
#include "lapack_prototypes.h"
#include "neighbor_pairs.h"
#include "cpu_dispatch.h"
#include "neutral_projector.h"

/* Neighbors are grouped into blocks of at most this many orbitals. */
enum { TileRows = 128 };

/* Matrix products in double precision replace products of single-precision
   overlaps only where the rounding of the latter changes a force by less. */
static const double RoundingLimit = 1e-9;

typedef struct {
  int neighbors, *first;
  Type_DS_VNA *overlap;
} Center;

static Center *centers;
static int center_count;

int Neutral_Projectors(void)
{
  const int l = List_YOUSO[35]+1;
  return l*l*List_YOUSO[34];
}

void Free_Neutral_Overlaps(void)
{
  for (int c=1; c<=center_count; c++){
    free(centers[c].first);
    free(centers[c].overlap);
  }
  free(centers);
  centers = NULL;
  center_count = 0;
}

void Allocate_Neutral_Overlaps(void)
{
  static int reported;
  const size_t size = 4*sizeof(Type_DS_VNA)*Neutral_Projectors();
  size_t total = 0;
  Free_Neutral_Overlaps();
  centers = Force_Zeros((size_t)Matomnum+1, sizeof(*centers));
  center_count = Matomnum;
  for (int c=1; c<=Matomnum; c++){
    int g = M2G[c], last = FNAN[g];
    int *first = Force_Zeros((size_t)last+2, sizeof(*first));
    for (int h=0; h<=last; h++)
      first[h+1] = first[h]+Spe_Total_NO[WhatSpecies[natn[g][h]]];
    centers[c] = (Center){last, first, Force_Buffer(first[last+1], size, 0)};
    total += first[last+1]*size;
  }
  if (!reported) PrintMemory("Set_ProExpn_VNA: DS_VNA", total, NULL);
  reported = 1;
}

static Type_DS_VNA *overlap_row(const Center *center, int derivative, int row)
{
  size_t rows = center->first[center->neighbors+1];
  return center->overlap+(derivative*rows+row)*Neutral_Projectors();
}

Type_DS_VNA *Neutral_Overlap(int derivative, int center, int neighbor)
{
  return overlap_row(centers+center, derivative, centers[center].first[neighbor]);
}

static int tile_capacity(void)
{
  return TileRows>List_YOUSO[7] ? TileRows : List_YOUSO[7];
}

/* The tile starting at a neighbor ends before the returned index. */
static int tile_end(const Center *center, int h)
{
  int end = h+1;
  while (end<=center->neighbors && center->first[end+1]-center->first[h]<=TileRows) end++;
  return end;
}

static double *projector_energies(int species)
{
  double *energy = Force_Buffer(Neutral_Projectors(), sizeof(*energy), 0);
  int p = 0;
  for (int l=0; l<=List_YOUSO[35]; l++)
    for (int r=0; r<List_YOUSO[34]; r++)
      for (int m=0; m<=2*l; m++) energy[p++] = VNA_proj_ene[species][l][r];
  return energy;
}

static double *tile_buffer(int cols)
{
  return Aligned_Buffer((size_t)tile_capacity()*cols);
}

static void load_overlaps(const Center *center, int h, int end, double *out)
{
  const Type_DS_VNA *in = overlap_row(center, 0, center->first[h]);
  size_t count = (size_t)(center->first[end]-center->first[h])*Neutral_Projectors();
  for (size_t k=0; k<count; k++) out[k] = in[k];
}

/* Products retain the precision of the stored overlaps. The sums over
   projectors are accumulated in double precision. */
OPENMX_AVX2
static void add_projected(const Type_DS_VNA *left, const Type_DS_VNA *right, int cols,
                          int width, const double *energy, double *out)
{
  int j = 0;
  for (; j+4<=cols; j+=4){
    const Type_DS_VNA *r0 = right+(size_t)j*width, *r1 = r0+width, *r2 = r1+width, *r3 = r2+width;
    double s0 = 0.0, s1 = 0.0, s2 = 0.0, s3 = 0.0;
#pragma omp simd reduction(+:s0,s1,s2,s3)
    for (int p=0; p<width; p++){
      s0 += energy[p]*(left[p]*r0[p]);
      s1 += energy[p]*(left[p]*r1[p]);
      s2 += energy[p]*(left[p]*r2[p]);
      s3 += energy[p]*(left[p]*r3[p]);
    }
    out[j] += s0;
    out[j+1] += s1;
    out[j+2] += s2;
    out[j+3] += s3;
  }
  for (; j<cols; j++){
    const Type_DS_VNA *r = right+(size_t)j*width;
    double sum = 0.0;
#pragma omp simd reduction(+:sum)
    for (int p=0; p<width; p++) sum += energy[p]*(left[p]*r[p]);
    out[j] += sum;
  }
}

/* Every pair of sites is evaluated once. The orientation depends only
   on the pair, so that all centers contribute to the same block. */
static int stored_pair(int a, int b, int pair, int reverse)
{
  return a==b ? pair>reverse : a<b;
}

/* Return the neighbor index of the stored block or a negative value. */
static int center_pair(int c, int h, int q)
{
  const int *site = natn[M2G[c]], pair = RMI1[c][h][q];
  return pair>0 && stored_pair(site[h], site[q], pair, RMI1[c][q][h]) ? pair : -1;
}

typedef struct {
  int neighbor, orbital;
} Row;

static void add_products(double ****matrix, int c, const Row *rows, int count, const double *energy)
{
  const Center *center = centers+c;
  const int *first = center->first, width = Neutral_Projectors();
  for (int start=0, end; start<=center->neighbors; start=end){
    end = tile_end(center, start);
    for (int n=0; n<count; n++){
      int h = rows[n].neighbor, i = rows[n].orbital;
      double ***blocks = matrix[F_G2M[natn[M2G[c]][h]]];
      for (int q=start; q<end; q++){
        int pair = center_pair(c, h, q);
        if (pair>0)
          add_projected(overlap_row(center,0,first[h]+i), overlap_row(center,0,first[q]),
                        first[q+1]-first[q], width, energy, blocks[pair][i]);
      }
    }
  }
}

/* Each thread adds to a contiguous range of rows, selected by the number
   of products in each row. Threads can split the orbitals of one atom. */
static void add_owned_rows(double ****matrix, const double *cost, const double *start,
                           double lower, double upper)
{
  Row *rows = Force_Buffer(TileRows, sizeof(*rows), 0);
  unsigned int mode = Flush_Subnormals();
  for (int c=1; c<=Matomnum; c++){
    const int *first = centers[c].first, g = M2G[c];
    int count = 0;
    double begin;
    dtime(&begin);
    double *energy = projector_energies(WhatSpecies[g]);
    for (int h=0; h<=centers[c].neighbors; h++){
      int a = F_G2M[natn[g][h]];
      for (int i=0; i<first[h+1]-first[h]; i++){
        double position = start[a]+i*cost[a];
        if (position<lower || position>=upper) continue;
        rows[count++] = (Row){h,i};
        if (count==TileRows){
          add_products(matrix, c, rows, count, energy);
          count = 0;
        }
      }
    }
    add_products(matrix, c, rows, count, energy);
    free(energy);
    Finish_Pair_Time(g, begin);
  }
  Restore_Subnormals(mode);
  free(rows);
}

static double pair_cutoff(int a, int b)
{
  return Spe_Atom_Cut1[WhatSpecies[a]]+Spe_Atom_Cut1[WhatSpecies[b]];
}

void Neutral_Matrix(double ****matrix)
{
  const int atoms = Matomnum+MatomnumF;
  double *****blocks = Add_Neighbor_Rows(&matrix, 1, Spe_Total_NO, NULL);
  double *cost = Force_Zeros((size_t)atoms+1, sizeof(*cost));
  double *start = Force_Zeros((size_t)atoms+2, sizeof(*start));
#pragma omp parallel for schedule(static) reduction(+:cost[:atoms+1])
  for (int c=1; c<=Matomnum; c++){
    const int *first = centers[c].first;
    for (int h=0; h<=centers[c].neighbors; h++)
      for (int q=0; q<=centers[c].neighbors; q++)
        if (center_pair(c,h,q)>0) cost[F_G2M[natn[M2G[c]][h]]] += first[q+1]-first[q];
  }
  for (int a=1; a<=atoms; a++)
    start[a+1] = start[a]+cost[a]*Spe_Total_NO[WhatSpecies[F_M2G[a]]];
  const double total = start[atoms+1];

#pragma omp parallel
  {
#pragma omp for schedule(static)
    for (int a=1; a<=Matomnum; a++){
      int g = M2G[a];
      for (int h=1; h<=FNAN[g]; h++)
        for (int i=0; i<Spe_Total_NO[WhatSpecies[g]]; i++)
          memset(matrix[a][h][i], 0, sizeof(double)*Spe_Total_NO[WhatSpecies[natn[g][h]]]);
    }
    int id = omp_get_thread_num(), team = omp_get_num_threads();
    add_owned_rows(blocks[0], cost, start, total*id/team, total*(id+1)/team);
  }
  free(start);
  free(cost);

  /* Finish the stored blocks before copying them to the reversed pairs. */
  Collect_Atom_Matrix(blocks, 1, Spe_Total_NO, FirstShell);
#pragma omp parallel for schedule(static)
  for (int a=1; a<=Matomnum; a++){
    int g = M2G[a];
    for (int h=1; h<=FNAN[g]; h++){
      int other = natn[g][h];
      double damping = dampingF(pair_cutoff(g,other), Dis[g][h]);
      if (damping==1.0 || !stored_pair(g,other,h,RMI1[a][h][0])) continue;
      for (int i=0; i<Spe_Total_NO[WhatSpecies[g]]; i++)
        for (int j=0; j<Spe_Total_NO[WhatSpecies[other]]; j++) matrix[a][h][i][j] *= damping;
    }
  }
  Exchange_Atom_Matrix(blocks, 1, Spe_Total_NO, FirstShell);
#pragma omp parallel for schedule(static)
  for (int a=1; a<=Matomnum; a++){
    int g = M2G[a];
    for (int h=1; h<=FNAN[g]; h++){
      int other = natn[g][h], reverse = RMI1[a][h][0];
      if (stored_pair(g,other,h,reverse)) continue;
      double **block = blocks[0][F_G2M[other]][reverse];
      for (int i=0; i<Spe_Total_NO[WhatSpecies[g]]; i++)
        for (int j=0; j<Spe_Total_NO[WhatSpecies[other]]; j++) matrix[a][h][i][j] = block[j][i];
    }
  }
  Free_Neighbor_Rows(blocks, 1);
}

/* The three contractions differ in the weight of the density matrix.
   Solvers with an asymmetric density need both orders for the center.
   The strain derivative carries two factors of the radial damping. */
enum { OrbitalWeight, CenterWeight, StrainWeight, Weights };

typedef struct {
  double *****density;
  int active[Weights];
  double *ones;
} Contraction;

/* Gradients on the two atoms and the factor of their separation. */
typedef struct {
  double neighbor[3], center[3], strain[3];
} PairTerm;

typedef struct {
  int center, begin, end;
} Tile;

/* Arrays of one thread for the rows of a tile and the columns of another. */
typedef struct {
  double *weights[Weights], *sums[Weights], *overlaps, *products;
  Type_DS_VNA *slopes;
} Workspace;

static Workspace new_workspace(const Contraction *work)
{
  const int width = Neutral_Projectors();
  Workspace space = {{NULL}};
  for (int w=0; w<Weights; w++){
    if (!work->active[w]) continue;
    space.weights[w] = tile_buffer(tile_capacity());
    space.sums[w] = tile_buffer(width);
  }
  space.overlaps = tile_buffer(width);
  space.products = Aligned_Buffer(List_YOUSO[7]);
  space.slopes = Force_Buffer((size_t)3*tile_capacity()*width, sizeof(*space.slopes), 0);
  return space;
}

static void free_workspace(Workspace *space)
{
  for (int w=0; w<Weights; w++){
    free(space->weights[w]);
    free(space->sums[w]);
  }
  free(space->overlaps);
  free(space->products);
  free(space->slopes);
}

static void clear_active(const Contraction *work, double *array[Weights], size_t size)
{
  for (int w=0; w<Weights; w++)
    if (work->active[w]) memset(array[w], 0, sizeof(double)*size);
}

static double block_norm(const Type_DS_VNA *block, size_t size)
{
  double sum = 0.0;
#pragma omp simd reduction(+:sum)
  for (size_t k=0; k<size; k++) sum += (double)block[k]*block[k];
  return sqrt(sum);
}

static inline double population(double *****density, int a, int pair, int i, int j)
{
  double value = density[0][a][pair][i][j];
  return SpinP_switch ? value+density[1][a][pair][i][j] : 2.0*value;
}

/* Weights of the orbitals of neighbors h and q in rows of the given length.
   Return the largest norm. */
static double weigh_pair(const Contraction *work, int c, int h, int q, int stride,
                         double *weights[Weights])
{
  const int g = M2G[c], *first = centers[c].first;
  const int left = natn[g][h], right = natn[g][q], a = F_G2M[left], b = F_G2M[right];
  const int pair = RMI1[c][h][q], reverse = RMI1[c][q][h];
  const double damping = dampingF(pair_cutoff(left,right), Dis[left][pair]);
  double norm[Weights] = {0.0}, largest = 0.0;
  for (int i=0; i<first[h+1]-first[h]; i++)
    for (int j=0; j<first[q+1]-first[q]; j++){
      const double value = damping*population(work->density,a,pair,i,j);
      const double term[Weights] = {
        2.0*value,
        work->active[CenterWeight] ? value+damping*population(work->density,b,reverse,j,i) : 0.0,
        2.0*damping*value
      };
      for (int w=0; w<Weights; w++)
        if (work->active[w]){
          weights[w][(size_t)i*stride+j] = term[w];
          norm[w] += term[w]*term[w];
        }
    }
  for (int w=0; w<Weights; w++) largest = fmax(largest, norm[w]);
  return sqrt(largest);
}

/* Contract the weights of two neighbors with products of their overlaps in
   the precision of the matrix elements, and clear the weights. */
static void contract_pair(const Contraction *work, const Center *center, int h, int q, int stride,
                          double *weights[Weights], const Type_DS_VNA *slopes, size_t direction,
                          double *products, double gradient[Weights][3])
{
  const int width = Neutral_Projectors(), cols = center->first[q+1]-center->first[q];
  for (int i=0; i<center->first[h+1]-center->first[h]; i++){
    for (int d=0; d<3; d++){
      memset(products, 0, sizeof(double)*cols);
      add_projected(slopes+d*direction+(size_t)i*width, overlap_row(center,0,center->first[q]),
                    cols, width, work->ones, products);
      for (int w=0; w<Weights; w++)
        for (int j=0; work->active[w] && j<cols; j++)
          gradient[w][d] += weights[w][(size_t)i*stride+j]*products[j];
    }
    for (int w=0; w<Weights; w++)
      if (work->active[w]) memset(weights[w]+(size_t)i*stride, 0, sizeof(double)*cols);
  }
}

/* Contract the weighted sums of overlaps with the slopes of a neighbor. */
static void contract_slopes(const double *sums, const Type_DS_VNA *slopes, size_t size,
                            size_t direction, double gradient[3])
{
  const Type_DS_VNA *dx = slopes, *dy = dx+direction, *dz = dy+direction;
  double x = 0.0, y = 0.0, z = 0.0;
#pragma omp simd reduction(+:x,y,z)
  for (size_t k=0; k<size; k++){
    x += sums[k]*dx[k];
    y += sums[k]*dy[k];
    z += sums[k]*dz[k];
  }
  gradient[0] += x;
  gradient[1] += y;
  gradient[2] += z;
}

/* Derivatives of the overlaps in a tile times the projector energies. Return
   the largest norm of the three directions for each neighbor. */
static void load_slopes(Tile tile, size_t direction, Type_DS_VNA *slopes, double *norm)
{
  const Center *center = centers+tile.center;
  const int width = Neutral_Projectors();
  double *energy = projector_energies(WhatSpecies[M2G[tile.center]]);
  for (int h=tile.begin; h<tile.end; h++){
    const int rows = center->first[h+1]-center->first[h];
    double largest = 0.0;
    for (int d=0; d<3; d++){
      const Type_DS_VNA *in = overlap_row(center, d+1, center->first[h]);
      Type_DS_VNA *out = slopes+d*direction;
      for (int i=0; i<rows; i++, in+=width, out+=width)
        for (int p=0; p<width; p++) out[p] = energy[p]*in[p];
      largest = fmax(largest, block_norm(slopes+d*direction, (size_t)rows*width));
    }
    *norm++ = largest;
    slopes += (size_t)rows*width;
  }
  free(energy);
}

/* Contributions of a center to the neighbors in a tile. The norms of the
   overlaps bound the rounding errors for each pair of neighbors. */
static void contract_tile(const Contraction *work, Tile tile, Workspace *space,
                          const double *norm, PairTerm *terms)
{
  const Center *center = centers+tile.center;
  const int *first = center->first+tile.begin, neighbors = tile.end-tile.begin;
  int width = Neutral_Projectors(), rows = first[neighbors]-first[0], end;
  const size_t direction = (size_t)rows*width;
  double one = 1.0, slope[neighbors], gradient[neighbors][Weights][3];
  memset(gradient, 0, sizeof(gradient));
  load_slopes(tile, direction, space->slopes, slope);
  clear_active(work, space->sums, direction);

  for (int start=0; start<=center->neighbors; start=end){
    end = tile_end(center, start);
    int cols = center->first[end]-center->first[start], used = 0;
    clear_active(work, space->weights, (size_t)rows*cols);
    for (int h=0; h<neighbors; h++)
      for (int q=start; q<end; q++){
        if (q==tile.begin+h || RMI1[tile.center][tile.begin+h][q]<0) continue;
        const size_t row = first[h]-first[0];
        double *weights[Weights];
        for (int w=0; w<Weights; w++)
          weights[w] = space->weights[w]+(work->active[w] ? row*cols+center->first[q]-center->first[start] : 0);
        const double size = weigh_pair(work, tile.center, tile.begin+h, q, cols, weights);
        if (0.5*FLT_EPSILON*size*slope[h]*norm[q]<RoundingLimit) used = 1;
        else contract_pair(work, center, tile.begin+h, q, cols, weights, space->slopes+row*width,
                           direction, space->products, gradient[h]);
      }
    if (!used) continue;
    load_overlaps(center, start, end, space->overlaps);
    for (int w=0; w<Weights; w++)
      if (work->active[w])
        F77_NAME(dgemm,DGEMM)("N","N",&width,&rows,&cols,&one,space->overlaps,&width,
                              space->weights[w],&cols,&one,space->sums[w],&width);
  }

  const int reaction = work->active[CenterWeight] ? CenterWeight : OrbitalWeight;
  for (int h=0; h<neighbors; h++){
    const size_t start = (size_t)(first[h]-first[0])*width, size = (size_t)(first[h+1]-first[h])*width;
    PairTerm *term = terms+tile.begin+h;
    for (int w=0; w<Weights; w++)
      if (work->active[w])
        contract_slopes(space->sums[w]+start, space->slopes+start, size, direction, gradient[h][w]);
    for (int d=0; d<3; d++){
      term->neighbor[d] += gradient[h][OrbitalWeight][d];
      term->center[d] -= gradient[h][reaction][d];
      term->strain[d] -= gradient[h][StrainWeight][d];
    }
  }
}

/* The on-site integrals and the radial damping involve two atoms only.
   The damped blocks already contain the products with the projectors. */
static void add_pair_terms(const Contraction *work, int a, int h, PairTerm *term)
{
  int g = M2G[a], other = natn[g][h], b = F_G2M[other];
  int rows = Spe_Total_NO[WhatSpecies[g]], cols = Spe_Total_NO[WhatSpecies[other]];
  double onsite[3] = {0.0};
  for (int i=0; i<rows; i++)
    for (int j=0; j<rows; j++){
      double value = population(work->density,a,0,i,j);
      for (int d=0; d<3; d++) onsite[d] += value*HVNA2[d+1][a][h][i][j];
    }

  double distance[4], slope[3] = {0.0}, forward = 0.0, backward = 0.0;
  double cutoff = pair_cutoff(g,other), damping = dampingF(cutoff, Dis[g][h]);
  if (damping!=1.0 && Damping_Gradient(g,0,h,cutoff,damping,distance,slope)){
    int reverse = RMI1[a][h][0];
    for (int i=0; i<rows; i++)
      for (int j=0; j<cols; j++){
        forward += population(work->density,a,h,i,j)*HVNA[a][h][i][j];
        backward += population(work->density,b,reverse,j,i)*HVNA[a][h][i][j];
      }
  }
  /* The endpoint and the center each contribute the radial term. */
  double radial = 2.0*forward+(work->active[CenterWeight] ? forward+backward : 2.0*forward);
  for (int d=0; d<3; d++){
    term->neighbor[d] -= onsite[d];
    term->center[d] += onsite[d]+radial*slope[d];
    term->strain[d] += onsite[d]+2.0*forward*slope[d];
  }
}

/* Every term is stored by center and neighbor before a serial sum, so
   the result does not depend on the assignment to threads. */
void Neutral_Derivatives(ForceDensity density, int forces, double *tensor)
{
  const int channels = SpinP_switch ? 2 : 1, width = Neutral_Projectors();
  const int asymmetric = Solver==5 || Solver==8 || Solver==11;
  Contraction work = {density.real, {forces, forces && asymmetric, tensor!=NULL}, Aligned_Buffer(width)};
  if (Cnt_switch) work.density = Primitive_Density(density.real, channels);
  for (int p=0; p<width; p++) work.ones[p] = 1.0;

  size_t *offset = Force_Zeros((size_t)Matomnum+2, sizeof(*offset));
  for (int c=1; c<=Matomnum; c++) offset[c+1] = offset[c]+centers[c].neighbors+1;
  PairTerm *terms = Force_Zeros(offset[Matomnum+1], sizeof(*terms));
  Tile *tiles = Force_Buffer(offset[Matomnum+1], sizeof(*tiles), 0);
  double *norm = Force_Buffer(offset[Matomnum+1], sizeof(*norm), 0);
  int count = 0, end;
  for (int c=1; c<=Matomnum; c++)
    for (int h=1; h<=centers[c].neighbors; h=end){
      end = tile_end(centers+c, h);
      tiles[count++] = (Tile){c, h, end};
    }

#pragma omp parallel
  {
    Workspace space = new_workspace(&work);
    unsigned int mode = Flush_Subnormals();
#pragma omp for schedule(static)
    for (int c=1; c<=Matomnum; c++)
      for (int h=0; h<=centers[c].neighbors; h++)
        norm[offset[c]+h] = block_norm(Neutral_Overlap(0,c,h),
                                       (size_t)(centers[c].first[h+1]-centers[c].first[h])*width);
#pragma omp for schedule(dynamic)
    for (int t=0; t<count; t++){
      int c = tiles[t].center;
      double begin;
      dtime(&begin);
      contract_tile(&work, tiles[t], &space, norm+offset[c], terms+offset[c]);
      Finish_Pair_Time(M2G[c], begin);
    }
#pragma omp for schedule(static)
    for (int a=1; a<=Matomnum; a++)
      for (int h=1; h<=FNAN[M2G[a]]; h++) add_pair_terms(&work, a, h, terms+offset[a]+h);
    Restore_Subnormals(mode);
    free_workspace(&space);
  }
  free(tiles);
  free(norm);
  free(work.ones);
  if (Cnt_switch) Free_Primitive_Density(work.density, channels);

  double (*gradient)[3] = Force_Zeros((size_t)atomnum+1, sizeof(*gradient)), strain[9] = {0.0};
  for (int c=1; c<=Matomnum; c++){
    int g = M2G[c];
    for (int h=1; h<=FNAN[g]; h++){
      const PairTerm *term = terms+offset[c]+h;
      double separation[3];
      Neighbor_Offset(g, h, separation);
      for (int d=0; d<3; d++){
        gradient[g][d] += term->center[d];
        gradient[natn[g][h]][d] += term->neighbor[d];
        for (int t=0; t<3; t++) strain[3*d+t] += term->strain[d]*separation[t];
      }
    }
  }
  free(terms);
  free(offset);
  if (tensor) MPI_Allreduce(strain, tensor, 9, MPI_DOUBLE, MPI_SUM, mpi_comm_level1);
  if (forces){
    int rank;
    MPI_Comm_rank(mpi_comm_level1, &rank);
    MPI_Allreduce(MPI_IN_PLACE, gradient, 3*(atomnum+1), MPI_DOUBLE, MPI_SUM, mpi_comm_level1);
    for (int a=1; a<=Matomnum; a++){
      int g = M2G[a];
      Report_Force_Term("4B", rank, a, gradient[g][0], gradient[g][1], gradient[g][2]);
      for (int d=0; d<3; d++){
        Gxyz[g][41+d] = gradient[g][d];
        Gxyz[g][17+d] += gradient[g][d];
      }
    }
  }
  free(gradient);
}
