/* Kinetic energy and full local-projector derivatives. */
#include <stdio.h>
#include <stdlib.h>
#include "openmx_common.h"
#include "force_density.h"

typedef struct {
  int index, species, orbitals;
} Endpoint;

static Endpoint endpoint(int g, int h)
{
  int other = natn[g][h], species = WhatSpecies[other];
  return (Endpoint){F_G2M[other], species, Spe_Total_CNO[species]};
}

/* Contract only the outer orbital. The index on the local potential
   always ranges over primitive orbitals. */
static inline double element(double *****overlap, Endpoint site, int k, int i, int l, int d)
{
  double **block = overlap[d][site.index][k];
  if (!Cnt_switch) return block[i][l];
  double value = 0.0;
  for (int p=0; p<Spe_Specified_Num[site.species][i]; p++){
    int orbital = Spe_Trans_Orbital[site.species][i][p];
    value += CntCoes[site.index][i][p]*block[orbital][l];
  }
  return value;
}

static inline void factors(double *****overlap, Endpoint site, int k, int i, int l,
                           int derivative, double vector[3])
{
  if (derivative){
    for (int d=0; d<3; d++) vector[d] = element(overlap, site, k, i, l, d+1);
  }
  else vector[0] = vector[1] = vector[2] = element(overlap, site, k, i, l, 0);
}

/* Differentiate one endpoint at a time. An endpoint on the moving
   atom sees all shared projectors. Otherwise only the projector on
   that atom moves, with the opposite derivative. */
static void local_derivative(int a, int h, int q, Endpoint left, Endpoint right,
                             int i, int j, int reverse, double *****overlap,
                             dcomplex gradient[3][3])
{
  int g = M2G[a], moving = (reverse ? q : h)==0;
  int channels = SpinP_switch==3 ? 3 : SpinP_switch+1;
  for (int k=0; k<=(moving ? FNAN[g] : 0); k++){
    int u = h ? RMI1[a][h][k] : k;
    int v = q ? RMI1[a][q][k] : k;
    if (u<0 || v<0) continue;
    Endpoint site = endpoint(g, k);
    int count = Spe_Total_NO[site.species];
    dcomplex sum[3][3] = {0};
    for (int m=0; m<count; m++){
      double x[3];
      factors(overlap, left, u, i, m, !reverse, x);
      for (int n=0; n<count; n++){
        double y[3];
        factors(overlap, right, v, j, n, reverse, y);
        for (int s=0; s<channels; s++){
          dcomplex potential = SpinP_switch==3
            ? NC_v_eff[s==1][s!=0][site.index][m][n]
            : (dcomplex){v_eff[s][site.index][m][n], 0.0};
          for (int d=0; d<3; d++){
            sum[d][s].r += potential.r*x[d]*y[d];
            if (SpinP_switch==3) sum[d][s].i += potential.i*x[d]*y[d];
          }
        }
      }
    }
    double sign = moving ? 1.0 : -1.0;
    for (int d=0; d<3; d++){
      for (int s=0; s<channels; s++){
        gradient[d][s].r += sign*sum[d][s].r;
        gradient[d][s].i += sign*sum[d][s].i;
      }
    }
  }
}

static void full_gradient(int a, int h, int q, Endpoint left, Endpoint right,
                          int i, int j, double *****overlap, dcomplex gradient[3][3])
{
  local_derivative(a, h, q, left, right, i, j, 0, overlap, gradient);
  if (h || q){
    local_derivative(a, h, q, left, right, i, j, 1, overlap, gradient);
    return;
  }
  /* Keep the on-site conventions of the real and spinor paths. */
  if (SpinP_switch==3){
    for (int d=0; d<3; d++)
      for (int s=0; s<3; s++){
        gradient[d][s].r *= 2.0;
        gradient[d][s].i *= 2.0;
      }
  }
  else {
    dcomplex transposed[3][3] = {0};
    local_derivative(a, h, q, left, right, j, i, 0, overlap, transposed);
    for (int d=0; d<3; d++)
      for (int s=0; s<=SpinP_switch; s++) gradient[d][s].r += transposed[d][s].r;
  }
}

void Kinetic_Derivatives(double *****kinetic, double *****overlap, ForceDensity density,
                         StressPart *stress, int rank)
{
  double *****matrix = Cnt_switch ? CntH0 : kinetic;
  int full = !stress && Hub_U_occupation==1 && ((Hub_U_switch && F_U_flag)
          || Constraint_NCS_switch>=1 || Zeeman_NCS_switch || Zeeman_NCO_switch);
  int spinor = SpinP_switch==3 && density.imag!=NULL;
#pragma omp parallel
  {
    ForceRange range = Force_Range(Matomnum);
    int a, g, species;
    double begin, end;
    while (Next_Force_Atom(&range, &a, &g, &species, &begin)){
      double force[3] = {0.0};
      /* Without a full local potential at least one endpoint must
         coincide with the moving atom. Retain both spinor orientations. */
      int last = full || spinor ? FNAN[g] : 0;
      for (int h=0; h<=last; h++){
        Endpoint left = endpoint(g, h);
        int upper = !full && h ? 0 : FNAN[g];
        for (int q=spinor ? 0 : h; q<=upper; q++){
          int pair = RMI1[a][h][q];
          if (pair<0) continue;
          Endpoint right = endpoint(g, q);
          int neighbor = h ? h : q;
          double term[3] = {0.0};
          double *sum = stress ? term : force;
          double factor = Pair_Multiplicity(h, q, spinor);
          for (int i=0; i<left.orbitals; i++){
            for (int j=0; j<right.orbitals; j++){
              dcomplex gradient[3][3] = {0};
              if (full) full_gradient(a, h, q, left, right, i, j, overlap, gradient);
              for (int d=0; d<3; d++){
                if (F_Kin_flag && (!h || !q)){
                  double v = matrix[d+1][a][neighbor][h ? j : i][h ? i : j];
                  gradient[d][0].r += v;
                  gradient[d][1].r += v;
                }
                sum[d] += Spin_Trace(density, left.index, pair, i, j, spinor, factor,
                                     gradient[d][0], gradient[d][1], gradient[d][2]);
              }
            }
          }
          if (stress){
            double offset[3];
            Neighbor_Offset(g, neighbor, offset);
            Add_Stress_Product(stress[range.id], 0.5, offset[0], offset[1], offset[2],
                               term[0], term[1], term[2]);
          }
        }
      }
      if (!stress){
        Report_Force_Term("2", rank, a, force[0], force[1], force[2]);
        for (int d=0; d<3; d++) Gxyz[g][17+d] += force[d];
      }
      dtime(&end);
      time_per_atom[g] += end-begin;
    }
  }
}
