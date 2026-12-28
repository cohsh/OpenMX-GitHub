#ifndef OPENMX_NEIGHBOR_PAIRS_H
#define OPENMX_NEIGHBOR_PAIRS_H

#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "radial_bessel.h"

static inline int Neighbor_Pair_Count(void)
{
  int count = 0;
  for (int a=0; a<Matomnum; a++){
    int last = FNAN[M2G[a+1]];
    if (last<0 || last>=INT_MAX-count){
      fprintf(stderr, "Invalid number of local neighbor pairs.\n");
      abort();
    }
    count += last+1;
  }
  return count;
}

/* List local atoms in order, with the on-site block first for each atom.
   The caller owns both arrays. Neighbor indices refer to periodic images. */
static inline int Neighbor_Pairs(int **atoms, int **neighbors)
{
  int count = Neighbor_Pair_Count();
  *atoms = Force_Buffer((size_t)count+1, sizeof(**atoms), 0);
  *neighbors = Force_Buffer((size_t)count+1, sizeof(**neighbors), 0);
  int pair = 0;
  for (int a=0; a<Matomnum; a++){
    int last = FNAN[M2G[a+1]];
    for (int h=0; h<=last; h++){
      (*atoms)[pair] = a+1;
      (*neighbors)[pair++] = h;
    }
  }
  return count;
}

static inline int Next_Neighbor_Pair(ForceRange *range, const int *atoms,
                                     const int *neighbors, int *atom,
                                     int *neighbor, double *start)
{
  if (range->begin==range->end) return 0;
  if (start) dtime(start);
  *atom = atoms[range->begin];
  *neighbor = neighbors[range->begin++];
  return 1;
}

typedef struct {
  int atom, h, global, left, right;
  double start, r, theta, phi, siT, coT, siP, coP;
} TwoCenterPair;

/* Keep the order of coordinate operations in each orientation. */
static inline int Next_Two_Center(ForceRange *range, const int *atoms,
                                  const int *neighbors, int reverse, TwoCenterPair *p)
{
  if (!Next_Neighbor_Pair(range,atoms,neighbors,&p->atom,&p->h,&p->start)) return 0;
  int g = p->global = M2G[p->atom];
  int neighbor = natn[g][p->h], image = ncn[g][p->h];
  p->left = WhatSpecies[reverse ? neighbor : g];
  p->right = WhatSpecies[reverse ? g : neighbor];
  double d[3], polar[3];
  for (int k=1; k<=3; k++){
    d[k-1] = reverse ? Gxyz[g][k] - Gxyz[neighbor][k] - atv[image][k]
                     : Gxyz[neighbor][k] + atv[image][k] - Gxyz[g][k];
  }
  xyz2spherical(d[0],d[1],d[2],0.0,0.0,0.0,polar);
  p->r = polar[0]<1.0e-10 ? 1.0e-10 : polar[0];
  p->theta = polar[1];
  p->phi = polar[2];
  p->siT = sin(p->theta);
  p->coT = cos(p->theta);
  p->siP = sin(p->phi);
  p->coP = cos(p->phi);
  return 1;
}

static inline void Pair_Harmonics(const TwoCenterPair *pair, int l, int m, int conjugate,
                                  dcomplex *y, dcomplex *dt, dcomplex *dp)
{
  double value[2], theta[2], phi[2];
  ComplexSH(l,m,pair->theta,pair->phi,value,theta,phi);
  *y = Complex(value[0],conjugate ? -value[1] : value[1]);
  *dt = Complex(theta[0],conjugate ? -theta[1] : theta[1]);
  *dp = Complex(phi[0],conjugate ? -phi[1] : phi[1]);
}

static inline int Next_Conjugate_Harmonic(const TwoCenterPair *p, int l, int *m,
                                           dcomplex *y, dcomplex *dt, dcomplex *dp)
{
  if (++*m>l) return 0;
  Pair_Harmonics(p,l,*m,1,y,dt,dp);
  return 1;
}

/* The second index is a projector number or an orbital shell. */
typedef struct {
  dcomplex ******projector;
  double ****radial;
  double *quadrature;
  SpinOrbitalBlock transforms;
  dcomplex ******orbitals[4];
} PairComponents;

typedef struct {
  int channels, radial, width;
} PairBasis;

PairBasis Pair_Basis(void);
size_t Pair_Orbital_Size(PairBasis basis);
void Report_Projector_Workspace(const char *name, PairBasis basis, int count, int max_l);
PairComponents Orbital_Components(PairBasis basis);
void Free_Pair_Components(PairComponents *c);

/* Visit each radial function once, in the order used by the orbital map. */
#define FOR_BASIS_SHELL(species, l, radial) \
  for ((l)=0; (l)<=Spe_MaxL_Basis[species]; (l)++) \
    for ((radial)=0; (radial)<Spe_Num_Basis[species][l]; (radial)++)

static inline dcomplex *Pair_Row(const PairComponents *c, int d, int l0, int radial,
                                  int i, int l1, int column)
{
  return c->projector ? c->projector[d][l0][radial][i][column]
                      : c->orbitals[d][l0][radial][i][l1][column];
}

static inline void Clear_Pair_Shell(const PairComponents *c, int l0, int radial,
                                    int l1, int column)
{
  for (int d=0; d<4; d++)
    for (int i=0; i<=2*l0; i++){
      dcomplex *row = Pair_Row(c,d,l0,radial,i,l1,column);
      for (int j=0; j<=2*l1; j++) row[j] = (dcomplex){0.0,0.0};
    }
}

static inline void Add_Pair_Components(const PairComponents *c, int l0, int radial,
                                       int i, int l1, int column, int j, double value,
                                       double dr, dcomplex y, dcomplex dt, dcomplex dp)
{
  const dcomplex angular[] = {y,y,dt,dp};
  for (int d=0; d<4; d++){
    dcomplex *x = Pair_Row(c,d,l0,radial,i,l1,column)+j;
    double factor = d==1 ? dr : value;
    x->r += angular[d].r*factor;
    x->i += angular[d].i*factor;
  }
}

typedef struct {
  const PairComponents *components;
  double value, derivative;
} PairExpansion;

static inline int Pair_Couples(int l0, int l1, int l)
{
  return abs(l1-l)<=l0 && l0<=l1+l;
}

/* Overlap and kinetic energy share the same angular coefficients. */
static inline void Expand_Pair(int l0, int radial, int l1, int column, int l, int m,
                               dcomplex y, dcomplex dt, dcomplex dp,
                               const PairExpansion *terms, int count)
{
  if (!Pair_Couples(l0,l1,l)) return;
  dcomplex phase = Im_pow(-1,-l0+l1+l);
  y = Cmul(phase,y);
  dt = Cmul(phase,dt);
  dp = Cmul(phase,dp);
  for (int m0=-l0; m0<=l0; m0++){
    int m1 = m0-m;
    if (abs(m1)>l1) continue;
    double coefficient = Gaunt(l0,m0,l1,m1,l,m);
    for (int n=0; n<count; n++)
      Add_Pair_Components(terms[n].components,l0,radial,l0+m0,l1,column,l1+m1,
                          coefficient*terms[n].value,coefficient*terms[n].derivative,y,dt,dp);
  }
}

static inline void Expand_Projectors(const TwoCenterPair *pair, const PairComponents *c,
                                     int l, const int *angular, int begin, int end)
{
  int m = -l-1, l0, radial;
  dcomplex y, dt, dp;
  while (Next_Conjugate_Harmonic(pair,l,&m,&y,&dt,&dp)){
    FOR_BASIS_SHELL(pair->left,l0,radial){
      for (int k=begin; k<end; k++){
        PairExpansion term = {c,c->radial[0][l0][radial][k],c->radial[1][l0][radial][k]};
        Expand_Pair(l0,radial,angular[k],k,l,m,y,dt,dp,&term,1);
      }
    }
  }
}

static inline void Transform_Shell(SpinOrbitalBlock block, const PairComponents *source,
                                   int l0, int radial, int l1, int column)
{
  for (int i=0; i<=2*l0; i++){
    for (int j=0; j<=2*l1; j++){
      dcomplex sum[4] = {{0}};
      for (int k=0; k<=2*l0; k++){
        dcomplex w = Conjg(Comp2Real[l0][i][k]);
        for (int d=0; d<4; d++){
          dcomplex a = Pair_Row(source,d,l0,radial,k,l1,column)[j];
          sum[d] = Cadd(sum[d],Cmul(w,a));
        }
      }
      for (int d=0; d<4; d++) block[d][i][j] = sum[d];
    }
  }
}

/* Samples are shared by all pairs in a single integral evaluation. */
typedef enum { PAIR_OVERLAP, PAIR_NONLOCAL, PAIR_NEUTRAL } PairMesh;

typedef struct {
  PairBasis basis;
  int points, stride;
  double step, *samples;
  const double *grid;
} PairOrbitals;

PairOrbitals Tabulate_Orbitals(PairBasis basis, PairMesh mesh);
PairComponents Projector_Components(const PairOrbitals *t, int count, int max_l);

static inline double *Orbital_Row(const PairOrbitals *t, int species, int l, int radial)
{
  size_t shell = ((size_t)species*t->basis.channels+l)*t->basis.radial+radial;
  return t->samples + shell*t->stride;
}

static inline double Pair_Momentum(const PairOrbitals *t, int i)
{
  return t->grid ? t->grid[i] : Radial_kmin+i*t->step;
}

static inline int Pair_Bessel(BesselTable *b, const TwoCenterPair *pair,
                              int max_l, const PairOrbitals *t)
{
  int left = Spe_MaxL_Basis[pair->left];
  int limit = 2*(left>max_l ? left : max_l);
  Tabulate_Bessel(b,limit,pair->r,t->points,t->grid,Radial_kmin,t->step,NULL);
  return limit;
}

/* Preserve ascending quadrature order for each projector and derivative. */
static inline void Project_Radial(const TwoCenterPair *pair, const PairComponents *c,
                                  const PairOrbitals *t, const BesselTable *b, int l,
                                  const int *angular, int begin, int end,
                                  const double *const *projectors)
{
  int l0, radial, n = t->points;
  double *value = c->quadrature, *slope = value+n;
  FOR_BASIS_SHELL(pair->left,l0,radial){
    const double *row = Orbital_Row(t,pair->left,l0,radial);
    for (int i=0; i<n; i++){
      value[i] = row[i]*b->value[l][i];
      slope[i] = row[n+i]*b->derivative[l][i];
    }
    for (int k=begin; k<end; k++){
      double sum = 0.0, dr = 0.0;
      if (Pair_Couples(l0,angular[k],l)){
        const double *p = projectors[k];
        for (int i=0; i<n; i++){
          sum += value[i]*p[i];
          dr += slope[i]*p[i];
        }
      }
      c->radial[0][l0][radial][k] = sum;
      c->radial[1][l0][radial][k] = dr;
    }
  }
}

static inline void Clear_Projectors(const TwoCenterPair *pair, const PairComponents *c,
                                     const int *angular, int begin, int end)
{
  int l0, radial;
  FOR_BASIS_SHELL(pair->left,l0,radial)
    for (int k=begin; k<end; k++) Clear_Pair_Shell(c,l0,radial,angular[k],k);
}

/* Complete the transformation to real harmonics in increasing m order.
   Only the real part contributes to these integrals and their gradients. */
static inline void Pair_Integral(const TwoCenterPair *p, SpinOrbitalBlock block,
                                 int row, int l, int m, double out[4])
{
  double sum[4] = {0.0};
  for (int k=0; k<=2*l; k++){
    dcomplex c = Comp2Real[l][l+m][k];
    for (int j=0; j<4; j++){
      dcomplex t = block[j][row][k];
      sum[j] += t.r*c.r - t.i*c.i;
    }
  }
  out[0] = sum[0];
  if (p->h==0){
    out[1] = out[2] = out[3] = 0.0;
    return;
  }
  out[1] = p->siT*p->coP*sum[1] + p->coT*p->coP/p->r*sum[2];
  out[2] = p->siT*p->siP*sum[1] + p->coT*p->siP/p->r*sum[2];
  out[3] = p->coT*sum[1] - p->siT/p->r*sum[2];
  if (fabs(p->siT)>=1.0e-13){
    out[1] -= p->siP/p->siT/p->r*sum[3];
    out[2] += p->coP/p->siT/p->r*sum[3];
  }
}

static inline void Write_Pair_Integral(const TwoCenterPair *p, SpinOrbitalBlock block,
                                       int row, int l, int m, int i, int j,
                                       double *****matrix, double scale)
{
  double result[4];
  Pair_Integral(p,block,row,l,m,result);
  for (int d=0; d<4; d++)
    matrix[d][p->atom][p->h][i][j] = (d==0 ? scale : -scale)*result[d];
}

static inline void Write_Pair_Shell(const TwoCenterPair *pair, SpinOrbitalBlock block,
                                    const PairComponents *source, int l0, int radial,
                                    int l1, int column, int row, int col, double *****matrix)
{
  Transform_Shell(block,source,l0,radial,l1,column);
  for (int i=0; i<=2*l0; i++)
    for (int j=0; j<=2*l1; j++)
      Write_Pair_Integral(pair,block,i,l1,j-l1,row+i,col+j,matrix,8.0);
}

/* A thread boundary may split the neighbors of one atom. */
static inline void Finish_Pair_Time(int global, double start)
{
  double end;
  dtime(&end);
#pragma omp atomic
  time_per_atom[global] += end-start;
}

#endif
