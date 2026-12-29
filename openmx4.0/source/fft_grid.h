#ifndef OPENMX_FFT_GRID_H
#define OPENMX_FFT_GRID_H

#include "fft_index.h"

/* AB and CB partitions own complete lines along different axes. */
static inline size_t FFT_LineStart(int rank, int ranks, int outer, int width)
{
  size_t lines = (size_t)outer*Ngrid2;
  return ((rank*lines + ranks-1)/ranks)*width;
}

static inline size_t FFT_CB_Start(int rank, int ranks)
{
  return FFT_LineStart(rank, ranks, Ngrid3, Ngrid1);
}

static inline double FFT_CB_Norm2(size_t index, int *k1, int *k2, int *k3)
{
  double x, y, z;
  OpenMX_FFT_CB_Vector(index, Ngrid1, Ngrid2, Ngrid3, rtv, k1, k2, k3, &x, &y, &z);
  return x*x + y*y + z*z;
}

/* The periodic potential has zero mean. A spherical cutoff replaces
   the singular zero mode by the analytic limit of the kernel. */
static inline void Apply_Coulomb_Kernel(double *real_part, double *imag_part,
                                        double g2, int zero, double radius)
{
  const double points = (double)Ngrid1*Ngrid2*Ngrid3;
  double factor;
  if (zero){
    if (radius==0.0){
      *real_part = *imag_part = 0.0;
      return;
    }
    factor = 2.0*PI*radius*radius/points;
  }
  else {
    factor = (4.0*PI/points)/g2;
    if (radius!=0.0) factor *= 1.0-cos(sqrt(g2)*radius);
  }
  *real_part *= factor;
  *imag_part *= factor;
}

static inline void Apply_CB_Coulomb_Kernel(double *re, double *im, double radius,
                                          int rank, int ranks)
{
  const size_t start = FFT_CB_Start(rank, ranks);
  for (int i=0; i<My_NumGridB_CB; i++){
    int k1, k2, k3;
    double g2 = FFT_CB_Norm2(start+i, &k1, &k2, &k3);
    Apply_Coulomb_Kernel(&re[i], &im[i], g2, start+i==0, radius);
  }
}
#endif
