/* Atomic Hartree quadrature shared by energy, forces and stress.
   Based on the two-center integral in OpenMX Total_Energy.c. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "openmx_common.h"
#include "eh0.h"
#include "neighbor_pairs.h"

typedef enum { ON_SITE, OFF_SITE, AT_CUTOFF } IntegralKind;
typedef struct {
  int density, potential;
  IntegralKind kind;
  double distance;
} RadialKey;

typedef struct {
  double energy, slope;
} Integral;

static Integral integrate(RadialKey key, size_t begin, size_t end)
{
  const int grid = Spe_Spe2Ban[key.density], v = key.potential;
  Integral sum = {0};
  for (size_t i=begin; i<end; i++){
    double x = GridX_EH0[grid][i], y = GridY_EH0[grid][i];
    double z = GridZ_EH0[grid][i] - key.distance;
    double r2 = x*x + y*y + z*z;
    double r = sqrt(r2), log_r = 0.5*log(r2);
    double rho = Arho_EH0[grid][i], weight = Wt_EH0[grid][i];
    if (key.kind!=AT_CUTOFF && r<1.0e-10) r = 1.0e-10;
    double value = VH_AtomF(v, Spe_Num_Mesh_VPS[v], log_r, r,
                            Spe_VPS_XV[v], Spe_VPS_RV[v], Spe_VH_Atom[v]);
    sum.energy += weight*value*rho;
    if (key.kind==OFF_SITE){
      double slope = Dr_VH_AtomF(v, Spe_Num_Mesh_VPS[v], log_r, r,
                                 Spe_VPS_XV[v], Spe_VPS_RV[v], Spe_VH_Atom[v]);
      sum.slope -= weight*rho*slope*z/r;
    }
  }
  return sum;
}

static Integral radial_integral(RadialKey key)
{
  int grid = Spe_Spe2Ban[key.density];
  Integral sum = integrate(key, 0, TGN_EH0[grid]);
  sum.energy *= dv_EH0[grid];
  sum.slope *= dv_EH0[grid];
  return sum;
}

void EH0_TwoCenter_at_Cutoff(int first, int second, double value[4])
{
  int grid = Spe_Spe2Ban[first], capacity = omp_get_max_threads();
  RadialKey key = {first, second, AT_CUTOFF, Spe_Atom_Cut1[first]+Spe_Atom_Cut1[second]};
  double *partial = Force_Zeros(capacity, sizeof(*partial));
#pragma omp parallel
  {
    ForceRange range = Force_Range(TGN_EH0[grid]);
    partial[range.id] = integrate(key, range.begin, range.end).energy;
  }
  double sum = 0.0;
  for (int t=0; t<capacity; t++) sum += partial[t];
  free(partial);
  value[0] = sum*dv_EH0[grid];
  value[1] = value[2] = value[3] = 0.0;
}

static void prepare_grids(void)
{
  const double spacing = PI/sqrt(16.0*600.0);
  Max_Nd = 0;
  for (int s=0; s<SpeciesNum; s++){
    int n = 2*(int)(Spe_Atom_Cut1[s]/spacing)+1;
    if (Max_Nd<n) Max_Nd = n;
    Spe_Spe2Ban[s] = s;
    TGN_EH0[s] = n*CoarseGL_Mesh;
  }
  Max_TGN_EH0 = Max_Nd*CoarseGL_Mesh + 10;
  Allocate_Arrays(4);

#pragma omp parallel for schedule(static)
  for (int s=0; s<SpeciesNum; s++){
    double cutoff = Spe_Atom_Cut1[s];
    int n = TGN_EH0[s]/CoarseGL_Mesh;
    double dx = 2.0*cutoff/(double)(n-1);
    dv_EH0[s] = dx;
    for (int j=0; j<n; j++){
      double z = dx*(double)j - cutoff;
      for (int k=0; k<CoarseGL_Mesh; k++){
        int i = j*CoarseGL_Mesh + k;
        double x = 0.50*(cutoff*CoarseGL_Abscissae[k] + cutoff);
        GridX_EH0[s][i] = x;
        GridY_EH0[s][i] = 0.0;
        GridZ_EH0[s][i] = z;
        Arho_EH0[s][i] = KumoF(Spe_Num_Mesh_PAO[s], 0.5*log(x*x + z*z),
                               Spe_PAO_XV[s], Spe_PAO_RV[s], Spe_Atomic_Den[s]);
        Wt_EH0[s][i] = PI*x*CoarseGL_Weight[k]*cutoff;
      }
    }
    if (level_stdout>=2)
      printf("<Calc_EH0> B spe=%2d 1D-grids=%2d 3D-grids=%2d\n",s,n,TGN_EH0[s]);
  }

  for (int i=0; i<SpeciesNum; i++){
    for (int j=0; j<SpeciesNum; j++){
      double value[4];
      EH0_TwoCenter_at_Cutoff(i, j, value);
      double reference = Spe_Core_Charge[i]*Spe_Core_Charge[j]/(Spe_Atom_Cut1[i]+Spe_Atom_Cut1[j]);
      EH0_scaling[i][j] = fabs(value[0])>1.0e-20 ? reference/value[0] : 0.0;
    }
  }
}

static RadialKey radial_key(int g, int h)
{
  RadialKey key = {WhatSpecies[g], WhatSpecies[natn[g][h]], h ? OFF_SITE : ON_SITE, Dis[g][h]};
  if (!isfinite(key.distance)){
    fprintf(stderr, "Nonfinite neighbor distance in atomic Hartree quadrature.\n");
    abort();
  }
  return key;
}

/* The reverse neighbor can have a different distance in floating point. */
static RadialKey directed_key(int a, int h, int reverse, int *center, int *neighbor)
{
  int g = M2G[a];
  *center = reverse ? natn[g][h] : g;
  *neighbor = reverse ? RMI1[a][h][0] : h;
  if (*neighbor<0 || *neighbor>FNAN[*center]){
    fprintf(stderr, "Invalid reverse neighbor in atomic Hartree quadrature.\n");
    abort();
  }
  return radial_key(*center, *neighbor);
}

static int compare_keys(const void *left, const void *right)
{
  const RadialKey *a = left, *b = right;
  if (a->density!=b->density) return a->density-b->density;
  if (a->potential!=b->potential) return a->potential-b->potential;
  if (a->kind!=b->kind) return a->kind<b->kind ? -1 : 1;
  return (a->distance>b->distance) - (a->distance<b->distance);
}

/* Project each derivative in its own periodic image, including translations
   of the central atom. Only the radial integral is independent of direction. */
static void project(int g, int h, Integral sum, double value[4])
{
  value[0] = sum.energy;
  value[1] = value[2] = value[3] = 0.0;
  if (!h) return;
  int other = natn[g][h], cell = ncn[g][h];
  double r = Dis[g][h];
  if (r<1.0e-10) r = 1.0e-10;
  for (int d=1; d<=3; d++){
    double delta = Gxyz[g][d] - (Gxyz[other][d] + atv[cell][d]);
    value[d] = sum.slope*delta/r;
  }
}

void EH0_TwoCenter(int g, int h, double value[4])
{
  project(g, h, radial_integral(radial_key(g,h)), value);
}

void Evaluate_EH0(int initialize, EH0Atom *atoms, StressPart *stress)
{
  if (initialize || alloc_first[32]) prepare_grids();
  int pairs = Neighbor_Pair_Count();
  if (!pairs) return;

  RadialKey *keys = Force_Buffer(pairs, 2*sizeof(*keys), 0);
  size_t count = 0, unique = 0;
  for (int a=1; a<=Matomnum; a++){
    for (int h=0; h<=FNAN[M2G[a]]; h++){
      for (int reverse=0; reverse<2; reverse++){
        int center, neighbor;
        keys[count++] = directed_key(a, h, reverse, &center, &neighbor);
      }
    }
  }
  qsort(keys, count, sizeof(*keys), compare_keys);
  for (size_t i=0; i<count; i++){
    if (!unique || compare_keys(&keys[unique-1], &keys[i]))
      keys[unique++] = keys[i];
  }

  Integral *sums = Force_Buffer(unique, sizeof(*sums), 0);
#pragma omp parallel
  {
#pragma omp for schedule(static)
    for (size_t i=0; i<unique; i++) sums[i] = radial_integral(keys[i]);

    ForceRange range = Force_Range(Matomnum);
    int a, g, species;
    double start;
    while (Next_Force_Atom(&range, &a, &g, &species, &start)){
      EH0Atom atom = {0};
      for (int h=0; h<=FNAN[g]; h++){
        double offset[3];
        if (stress) Neighbor_Offset(g, h, offset);
        for (int reverse=0; reverse<2; reverse++){
          int center, neighbor;
          RadialKey key = directed_key(a, h, reverse, &center, &neighbor);
          const RadialKey *match = bsearch(&key, keys, unique, sizeof(*keys), compare_keys);
          if (!match){
            fprintf(stderr, "Missing radial integral in atomic Hartree quadrature.\n");
            abort();
          }
          double value[4];
          project(center, neighbor, sums[match-keys], value);
          double factor = h ? EH0_scaling[key.density][key.potential] : 1.0;
          double signed_factor = reverse ? factor : -factor;
          atom.energy -= 0.25*factor*value[0];
          for (int d=0; d<3; d++) atom.gradient[d] += 0.5*signed_factor*value[d+1];
          if (stress)
            Add_Stress_Product(stress[range.id], 0.25*signed_factor,
                               offset[0], offset[1], offset[2], value[1], value[2], value[3]);
        }
      }
      if (atoms) atoms[a] = atom;
      Finish_Pair_Time(g, start);
    }
  }
  free(sums);
  free(keys);
}
