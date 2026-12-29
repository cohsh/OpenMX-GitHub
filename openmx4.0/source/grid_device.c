/* Optional, single-rank orbital grid for a fixed geometry. The host owns
   SCF state and commits a contribution only after the complete transfer. */
#include <limits.h>
#include <stdint.h>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "openmx_common.h"
#include "mpi.h"
#include "grid_device.h"
#include "cuda_device.h"

typedef struct {
  GridDevice gpu;
  GridPair *pairs;
  int *group;
  double *matrix;
  int points, values, pairs_used, overlaps, tiles, groups, elements, partials;
  int initialized, enabled, requested, fields, h_calls, d_calls;
} GridCache;

static GridCache cache;

static void discard_grid(void)
{
  GridDevice *d = &cache.gpu;
  void *buffers[] = {d->values, d->potential_index, d->pairs, d->owner, d->left,
                     d->right, d->partial, d->field, d->matrix};
  for (size_t i=0; i<sizeof(buffers)/sizeof(*buffers); i++)
    if (buffers[i]) cudaFree(buffers[i]);
  free(cache.pairs);
  free(cache.group);
  free(cache.matrix);
  cache.enabled = 0;
}

static int use_host(void)
{
  discard_grid();
  fprintf(stderr,"Orbital grid unavailable on CUDA, using CPU for this geometry.\n");
  return 0;
}

void grid_device_release(void)
{
  if (cache.requested)
    printf("<Grid> cuda_h=%d cuda_d=%d fallback=%d\n",
           cache.h_calls,cache.d_calls,!cache.enabled);
  if (cache.enabled) discard_grid();
  cache = (GridCache){0};
}

/* Bound all packed offsets, including products used inside the kernels. */
static int extend(int *size, long long count)
{
  if (count<0 || count>INT_MAX-*size) return 0;
  *size += (int)count;
  return 1;
}

typedef struct {
  int rows, points, values;
} GridAtom;

static int describe(GridAtom *atoms)
{
  int pairs = 0;
  for (int a=1; a<=Matomnum; a++){
    int global = M2G[a], species = WhatSpecies[global];
    int rows = Spe_Total_NO[species], n = GridN_Atom[global];
    if (rows<=0 || rows!=Spe_Total_CNO[species]) return 0;
    atoms[a] = (GridAtom){rows,cache.points,cache.values};
    if (!extend(&cache.points,n) || !extend(&cache.values,(long long)n*rows) ||
        !extend(&pairs,1LL+FNAN[global])) return 0;
    if (cache.groups<=FNAN[global]) cache.groups = FNAN[global]+1;
  }
  cache.pairs = malloc(sizeof(GridPair)*pairs);
  cache.group = malloc(sizeof(int)*((size_t)cache.groups+1));
  if (!cache.pairs || !cache.group) return 0;
  for (int h=0; h<cache.groups; h++){
    cache.group[h] = cache.tiles;
    for (int a=1; a<=Matomnum; a++){
      const int g = M2G[a];
      if (h>FNAN[g] || !NumOLG[a][h]) continue;
      const int b = F_G2M[natn[g][h]], n = NumOLG[a][h];
      if (n<0 || b<1 || b>Matomnum) return 0;
      const int tiles = 1+(n-1)/GridChunk;
      GridPair *p = &cache.pairs[cache.pairs_used++];
      *p = (GridPair){a,h,atoms[a].rows,atoms[b].rows,atoms[a].points,
                      atoms[a].values,atoms[b].values,cache.overlaps,n,
                      cache.elements,cache.tiles,tiles,cache.partials};
      long long size = (long long)p->rows*p->cols;
      if (!extend(&cache.overlaps,n) || !extend(&cache.tiles,tiles) ||
          !extend(&cache.elements,size) || !extend(&cache.partials,size*tiles)) return 0;
    }
  }
  cache.group[cache.groups] = cache.tiles;
  return cache.tiles>0;
}

static int upload(void *dest, const void *source, size_t bytes)
{
  return cudaMemcpy(dest,source,bytes,cudaMemcpyHostToDevice)==cudaSuccess;
}

static int upload_atoms(const GridAtom *atoms)
{
  GridDevice *d = &cache.gpu;
  for (int a=1; a<=Matomnum; a++){
    int n = GridN_Atom[M2G[a]], rows = atoms[a].rows;
    if (!n) continue;
    for (int point=0; point<n; point++)
      if ((unsigned)MGridListAtom[a][point]>=(unsigned)My_NumGridC) return 0;
    size_t bytes = sizeof(float)*rows*n;
    float *packed = malloc(bytes);
    if (!packed) return 0;
#pragma omp parallel for schedule(static)
    for (int i=0; i<n; i++)
      memcpy(packed+(size_t)i*rows,Orbs_Grid[a][i],sizeof(float)*rows);
    int ok = upload(d->values+atoms[a].values,packed,bytes);
    free(packed);
    if (!ok || !upload(d->potential_index+atoms[a].points,MGridListAtom[a],sizeof(int)*n))
      return 0;
  }
  return 1;
}

static int upload_pairs(void)
{
  GridDevice *d = &cache.gpu;
  int *owner = malloc(sizeof(int)*cache.tiles);
  int *seen = calloc(cache.points,sizeof(int));
  int ok = owner && seen;
  for (int i=0; ok && i<cache.pairs_used; i++){
    const GridPair *p = cache.pairs+i;
    const int *left = GListTAtoms1[p->atom][p->neighbor];
    const int *right = GListTAtoms2[p->atom][p->neighbor];
    for (int t=0; t<p->tiles; t++) owner[p->tile+t] = i;
    /* Verify the single-writer property before launching density kernels. */
    int center_points = GridN_Atom[M2G[p->atom]];
    int other_points = GridN_Atom[natn[M2G[p->atom]][p->neighbor]];
    for (int k=0; k<p->points; k++){
      if ((unsigned)left[k]>=(unsigned)center_points ||
          (unsigned)right[k]>=(unsigned)other_points){ ok = 0; break; }
      int *mark = &seen[p->center+left[k]];
      if (*mark==i+1){ ok = 0; break; }
      *mark = i+1;
    }
    ok = ok && upload(d->left+p->first,left,sizeof(int)*p->points)
            && upload(d->right+p->first,right,sizeof(int)*p->points);
  }
  if (ok) ok = upload(d->owner,owner,sizeof(int)*cache.tiles) &&
               upload(d->pairs,cache.pairs,sizeof(GridPair)*cache.pairs_used);
  free(seen);
  free(owner);
  return ok;
}

static int prepare(void)
{
  GridDevice *d = &cache.gpu;
  GridAtom *atoms = calloc((size_t)Matomnum+1,sizeof(GridAtom));
  if (!atoms) return 0;
  int ok = describe(atoms);
  cache.fields = SpinP_switch+1;
  if (ok && (size_t)cache.elements>SIZE_MAX/sizeof(double)/cache.fields) ok = 0;
  if (ok){
    int length = My_NumGridC>cache.points ? My_NumGridC : cache.points;
    cache.matrix = malloc(sizeof(double)*cache.elements*cache.fields);
#define RESERVE(member, n) (cudaMalloc((void **)&d->member,sizeof(*d->member)*(n))==cudaSuccess)
    ok = cache.matrix && RESERVE(values,cache.values) && RESERVE(potential_index,cache.points)
       && RESERVE(field,length) && RESERVE(matrix,cache.elements) && RESERVE(partial,cache.partials)
       && RESERVE(pairs,cache.pairs_used) && RESERVE(owner,cache.tiles)
       && RESERVE(left,cache.overlaps) && RESERVE(right,cache.overlaps)
       && upload_atoms(atoms) && upload_pairs();
#undef RESERVE
  }
  free(atoms);
  return ok;
}

static int ready(void)
{
  if (cache.initialized){
    if (cache.enabled && cache.fields!=SpinP_switch+1) return use_host();
    return cache.enabled;
  }
  cache.initialized = 1;
  const char *mode = getenv("OPENMX_GRID_BACKEND");
  if (!mode || !*mode || !strcmp(mode,"cpu")) return 0;
  cache.requested = 1;
  int ranks;
  MPI_Comm_size(MPI_COMM_WORLD,&ranks);
  if (strcmp(mode,"cuda") || ranks!=1 || Cnt_switch || CDDF_on ||
      (SpinP_switch!=0 && SpinP_switch!=1 && SpinP_switch!=3) ||
      sizeof(Type_Orbs_Grid)!=sizeof(float) || !single_cuda_device() || !prepare())
    return use_host();
  cache.enabled = 1;
  return 1;
}

static int download(double *host, const double *device, int count)
{
  if (cudaMemcpy(host,device,sizeof(double)*count,cudaMemcpyDeviceToHost)!=cudaSuccess)
    return 0;
  for (int k=0; k<count; k++) if (!isfinite(host[k])) return 0;
  return 1;
}

/* The same packed offsets identify the Hamiltonian and density blocks. */
static void transfer_blocks(double ****matrix, double *packed, int add_potential)
{
  for (int k=0; k<cache.pairs_used; k++){
    const GridPair *p = cache.pairs+k;
    double **block = matrix[p->atom][p->neighbor];
    for (int i=0; i<p->rows; i++){
      double *values = packed+p->matrix+i*p->cols;
      if (add_potential){
        for (int j=0; j<p->cols; j++) block[i][j] += values[j];
      }
      else memcpy(values,block[i],sizeof(double)*p->cols);
    }
  }
}

int grid_device_potential(double *****matrix)
{
  if (!ready()) return 0;
  GridDevice *d = &cache.gpu;
  /* Orbitals and overlap indices are spin independent. Reuse the same
     device workspace, but commit the additive update only if every
     component succeeded so a CPU retry cannot count one twice. */
  for (int spin=0; spin<cache.fields; spin++){
    double *packed = cache.matrix+(size_t)spin*cache.elements;
    if (!upload(d->field,Vpot_Grid[spin],sizeof(double)*My_NumGridC) ||
        !grid_quadrature(*d,cache.tiles,cache.pairs_used,GridVol) ||
        !download(packed,d->matrix,cache.elements)) return use_host();
  }
  for (int spin=0; spin<cache.fields; spin++)
    transfer_blocks(matrix[spin],cache.matrix+(size_t)spin*cache.elements,1);
  ++cache.h_calls;
  return 1;
}

int grid_device_density(double *****matrix, double *density)
{
  if (!ready()) return 0;
  GridDevice *d = &cache.gpu;
  /* The host contraction overwrites every field on fallback. */
  for (int spin=0; spin<cache.fields; spin++){
    transfer_blocks(matrix[spin],cache.matrix,0);
    size_t bytes = sizeof(double)*cache.points;
    if (!upload(d->matrix,cache.matrix,sizeof(double)*cache.elements) ||
        cudaMemset(d->field,0,bytes)!=cudaSuccess) return use_host();
    for (int h=0; h<cache.groups; h++){
      int start = cache.group[h], count = cache.group[h+1]-start;
      if (count && !grid_contract(*d,start,count)) return use_host();
    }
    if (!download(density+(size_t)spin*cache.points,d->field,cache.points)) return use_host();
  }
  ++cache.d_calls;
  return 1;
}
