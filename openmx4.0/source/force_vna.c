/* Neutral-atom potential derivatives shared between Force and Stress. */
#include <stdio.h>
#include <string.h>
#include <omp.h>
#include <stdlib.h>
#include <math.h>
#include "openmx_common.h"
#include "force_vna.h"
#include "force_density.h"

/* Use the same ordered sums on generic and AVX2 processors. A compiler
   without x86 runtime dispatch builds only the portable implementation. */
#if defined(__x86_64__) && defined(__GLIBC__) && defined(__has_attribute)
#if __has_attribute(target_clones)
#define VNA_DISPATCH __attribute__((target_clones("avx2","default")))
#endif
#endif
#ifndef VNA_DISPATCH
#define VNA_DISPATCH
#endif

int VNA_Projectors(void)
{
  const int l = List_YOUSO[35]+1;
  return l*l*List_YOUSO[34];
}

/* Each SIMD lane holds one independent orbital column. */
static inline int VNA_Pack(VNAPanel *panel, Type_DS_VNA **values, int cols, int count)
{
  int width = cols < VNA_PANEL ? cols : VNA_PANEL;
  for (int j=0; j<width; j++)
    for (int l=0; l<count; l++) panel[l][j] = values[j][l];
  return width;
}

/* Accumulate independent orbital columns in parallel lanes. The products
   retain the overlap precision. Sum magnetic components before weighting
   each radial projector, in the original order. */
VNA_DISPATCH
static void add_panel(double **block, int rows, int first, int width, int species,
                      Type_DS_VNA **left, const VNAPanel *panel)
{
  for (int i=0; i<rows; i++){
    double sum[VNA_PANEL] = {0};
    int p = 0;
    for (int l=0; l<=List_YOUSO[35]; l++){
      for (int r=0; r<List_YOUSO[34]; r++){
        double product[VNA_PANEL] = {0};
        for (int m=0; m<=2*l; m++, p++){
#pragma omp simd
          for (int j=0; j<VNA_PANEL; j++)
            product[j] += left[i][p]*panel[p][j];
        }
        double energy = VNA_proj_ene[species][l][r];
#pragma omp simd
        for (int j=0; j<VNA_PANEL; j++) sum[j] += energy*product[j];
      }
    }
    for (int j=0; j<width; j++) block[i][first+j] += sum[j];
  }
}

void VNA_Add(double **block, int rows, int cols, int species,
             Type_DS_VNA **left, Type_DS_VNA **right, VNAPanel *panel)
{
  int count = VNA_Projectors();
  for (int first=0; first<cols; first+=VNA_PANEL){
    int width = VNA_Pack(panel, right+first, cols-first, count);
    add_panel(block,rows,first,width,species,left,panel);
  }
}

VNAGradient VNA_Workspace(int tensor)
{
  VNAGradient work = {0};
  work.count = VNA_Projectors();
  work.panel = Force_Zeros(work.count, sizeof(*work.panel));
  work.axis = Real_Orbitals(tensor ? 12 : 3);
  if (tensor) work.stress = work.axis+3;
  return work;
}

void VNA_Release(VNAGradient work)
{
  Free_Real_Orbitals(work.axis);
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

VNA_DISPATCH
static void project(VNAGradient work, int a, int ah, int b, int bh,
                    int rows, int cols, int center, int transpose,
                    double ***stress, const double *distance)
{
  Type_DS_VNA **values = DS_VNA[0][b][bh];
  for (int first=0; first<cols; first+=VNA_PANEL){
    int width = VNA_Pack(work.panel, values+first, cols-first, work.count);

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

void VNA_Gradient(VNAGradient work, int center, int atom, int h, int q, double ***stress)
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
      if (stress) Neighbor_Offset(g, k, distance+1);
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
  double slope[3];
  int neighbor = Damping_Gradient(g, h, q, cutoff, weight, distance, slope);
  if (!neighbor) return;
  for (int d=0; d<3; d++){
    for (int i=0; i<rows; i++){
      for (int j=0; j<cols; j++){
        double value = HVNA[atom][neighbor][h ? j : i][h ? i : j];
        add_term(work, i, j, d, value*slope[d], h ? NULL : stress, distance);
      }
    }
  }
}

void VNA_Prepare(void)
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
          memcpy(DS_VNA[0][a][h][i], source[0][a][h][i], VNA_Projectors()*sizeof(Type_DS_VNA));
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
