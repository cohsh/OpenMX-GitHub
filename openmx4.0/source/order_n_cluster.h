#ifndef OPENMX_ORDER_N_CLUSTER_H
#define OPENMX_ORDER_N_CLUSTER_H

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "band_solver.h"

/* The central atom and its first neighbors precede all buffer orbitals.
   OpenMX offsets include the leading unused entry of a local row. */
static inline int local_cluster_layout(int atom, int *offset, int *core)
{
  int center = M2G[atom], count = 0;
  for (int h=0; h<=FNAN[center]+SNAN[center]; h++){
    int orbitals = band_orbitals(natn[center][h]);
    if (orbitals<0 || orbitals>INT_MAX-4-count){
      fprintf(stderr,"Invalid cluster orbital count.\n");
      abort();
    }
    if (offset) offset[h] = count+1;
    count += orbitals;
    if (core && h==FNAN[center]) *core = count;
  }
  return count;
}

static inline void local_cluster_matrix(int atom, const int *offset, int last,
                                        double ****blocks, double *matrix, int stride)
{
  int center = M2G[atom];
  for (int a=0; a<=last; a++){
    int left = natn[center][a];
    int rows = band_orbitals(left);
    for (int b=0; b<=last; b++){
      int pair = RMI1[atom][a][b];
      int cols = band_orbitals(natn[center][b]);
      for (int i=0; i<rows; i++){
        double *row = matrix+(size_t)(offset[a]-1+i)*stride+(offset[b]-1);
        if (pair<0) memset(row,0,sizeof(*row)*cols);
        else memcpy(row,blocks[S_G2M[left]][pair][i],sizeof(*row)*cols);
      }
    }
  }
}

#endif
