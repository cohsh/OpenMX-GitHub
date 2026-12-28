#ifndef OPENMX_RADIAL_BESSEL_H
#define OPENMX_RADIAL_BESSEL_H

#include "force_density.h"

/* A worker owns one table for a fixed mesh. Pair integrals need raw
   derivatives, while Fourier transforms need quadrature-weighted values. */
typedef struct {
  int capacity;
  double *work, **value, **derivative;
} BesselTable;

static inline void Free_Bessel_Table(BesselTable *b)
{
  free(b->work);
  free(b->value);
  *b = (BesselTable){0};
}

static inline void Tabulate_Bessel(BesselTable *b, int lmax, double scale,
                                   int count, const double *grid, double start,
                                   double step, const double *weight)
{
  const int n = lmax+2;
  if (b->capacity<n) {
    Free_Bessel_Table(b);
    int planes = weight ? 1 : 2;
    b->capacity = n;
    b->work = Force_Buffer(n, planes*((size_t)count+1)*sizeof(double), 0);
    b->value = Force_Buffer(n, planes*sizeof(double *), 0);
    if (!weight) b->derivative = b->value+n;
    for (int l=0; l<=lmax; ++l) {
      b->value[l] = b->work + planes*(n+(size_t)l*count);
      if (!weight) b->derivative[l] = b->value[l]+count;
    }
  }
  double *v = b->work, *d = weight ? NULL : v+n;
  for (int i=0; i<count; ++i) {
    double x = grid ? grid[i] : start+i*step;
    Spherical_Bessel(x*scale,lmax,v,d);
    for (int l=0; l<=lmax; ++l) {
      b->value[l][i] = weight ? v[l]*weight[i] : v[l];
      if (d) b->derivative[l][i] = d[l];
    }
  }
}

static inline double Trapezoid_Weight(int index)
{
  return index==0 || index==OneD_Grid ? 0.5 : 1.0;
}

static inline int Projector_Max_L(int species)
{
  int limit = 0;
  for (int p=1; p<=Spe_Num_RVPS[species]; ++p)
    if (limit<Spe_VPS_List[species][p]) limit = Spe_VPS_List[species][p];
  return limit;
}

#endif
