#ifndef OPENMX_FFT_INDEX_H
#define OPENMX_FFT_INDEX_H
#include <stddef.h>

/* Map 0 <= k < n to a signed FFT index. Odd grids have both signs of
   the highest frequency. Even grids use the negative Nyquist index. */
static inline int OpenMX_FFT_Index(int k, int n)
{
  return k <= (n - 1)/2 ? k : k - n;
}

/* Reciprocal lattice vectors are rows, with indices starting at one. */
static inline void OpenMX_FFT_Vector(int k1, int k2, int k3, int n1, int n2, int n3,
                                     const double basis[4][4], double *x, double *y, double *z)
{
  const double a = OpenMX_FFT_Index(k1, n1);
  const double b = OpenMX_FFT_Index(k2, n2);
  const double c = OpenMX_FFT_Index(k3, n3);
  *x = a*basis[1][1] + b*basis[2][1] + c*basis[3][1];
  *y = a*basis[1][2] + b*basis[2][2] + c*basis[3][2];
  *z = a*basis[1][3] + b*basis[2][3] + c*basis[3][3];
}

/* The CB layout stores complete lines with k1 varying fastest.
   At a line origin k1 is zero, giving the transverse wave vector. */
static inline void OpenMX_FFT_CB_Vector(size_t index, int n1, int n2, int n3,
                                        const double basis[4][4], int *k1, int *k2, int *k3,
                                        double *x, double *y, double *z)
{
  const size_t line = index/n1;
  *k1 = index%n1;
  *k2 = line%n2;
  *k3 = line/n2;
  OpenMX_FFT_Vector(*k1, *k2, *k3, n1, n2, n3, basis, x, y, z);
}

#endif
