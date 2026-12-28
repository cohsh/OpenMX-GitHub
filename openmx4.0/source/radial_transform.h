#ifndef OPENMX_RADIAL_TRANSFORM_H
#define OPENMX_RADIAL_TRANSFORM_H

typedef enum { LINEAR_RADIUS, SQUARED_RADIUS, GAUSS_RADIUS } RadialRule;
typedef struct RadialWork RadialWork;

typedef struct {
  int species, count;
  const double *radius;
  RadialWork *work;
} RadialTransform;

typedef void (*RadialRows)(RadialTransform *t);

void Run_Radial_Transform(const char *label, const char *description,
                          const char *suffix, RadialRule rule, int pao_grid,
                          RadialRows rows);
/* Samples live for one species. During I/O and distribution count is zero
   and no radial functions are evaluated. */
double *Radial_Samples(RadialTransform *t);
double *Radial_Basis(RadialTransform *t, int l, int orbital);
void Radial_Row(RadialTransform *t, int l, double *output,
                const double *first, const double *second);

#endif
