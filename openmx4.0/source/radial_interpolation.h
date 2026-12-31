#ifndef OPENMX_RADIAL_INTERPOLATION_H
#define OPENMX_RADIAL_INTERPOLATION_H

#include <math.h>

/* Four samples whose weighted sums give a tabulated function and its slope. */
struct radial_stencil { int sample[4]; double value[4], slope[4]; };

static inline double radial_sum(const struct radial_stencil *s,
                                const double *yv, int derivative)
{
  const double *weight = derivative ? s->slope : s->value;
  return weight[0]*yv[s->sample[0]] + weight[1]*yv[s->sample[1]]
       + weight[2]*yv[s->sample[2]] + weight[3]*yv[s->sample[3]];
}

/* OpenMX cubic interpolation on segment m of a nonuniform radial mesh.
   Reflect a missing neighbor at either endpoint without reading past the
   table. */
static inline void segment_stencil(struct radial_stencil *s, int n, int m,
                                   double r, const double *rv)
{
  const double h2 = rv[m]-rv[m-1];
  const double h1 = m==1 ? -(h2+(rv[2]-rv[1])) : rv[m-1]-rv[m-2];
  const double h3 = m==n-1 ? -(h1+h2) : rv[m+1]-rv[m];
  const double a1 = h1/h2/(h1+h2), a2 = h2/h1/(h1+h2);
  const double a3 = h2/h3/(h2+h3), a4 = h3/h2/(h2+h3);
  const double y1 = (r-rv[m-1])/h2, y2 = (r-rv[m])/h2;
  const double p1 = h2*y1*y2*y2, p2 = h2*y1*y1*y2;
  const double d1 = y2*(y2+2.0*y1), d2 = y1*(y1+2.0*y2);

  s->sample[0] = m==1 ? 2 : m-2;
  s->sample[1] = m-1;
  s->sample[2] = m;
  s->sample[3] = m==n-1 ? s->sample[0] : m+1;
  s->value[0] = -a2*p1;
  s->value[1] = y2*y2*(3.0+2.0*y2) + (a2-a1)*p1 - a4*p2;
  s->value[2] = y1*y1*(3.0-2.0*y1) + a1*p1 + (a4-a3)*p2;
  s->value[3] = a3*p2;
  s->slope[0] = -a2*d1;
  s->slope[1] = 6.0*y1*y2/h2 + (a2-a1)*d1 - a4*d2;
  s->slope[2] = -6.0*y1*y2/h2 + a1*d1 + (a4-a3)*d2;
  s->slope[3] = a3*d2;
}

/* Continue a function of angular momentum l toward the origin from its value
   and slope at mesh index four: an even quadratic for l=0, an odd cubic for
   l=1, and quadratic and cubic terms for larger l. */
static inline void origin_stencil(struct radial_stencil *s, int n, int l,
                                  double r, const double *rv)
{
  const double rm = rv[4], t = r/rm;
  double value[2], slope[2];
  if (l==0){
    value[0] = 1.0;
    value[1] = 0.5*rm*(t*t-1.0);
    slope[0] = 0.0;
    slope[1] = t;
  }
  else if (l==1){
    value[0] = 0.5*t*(3.0-t*t);
    value[1] = 0.5*r*(t*t-1.0);
    slope[0] = 1.5*(1.0-t*t)/rm;
    slope[1] = 0.5*(3.0*t*t-1.0);
  }
  else {
    value[0] = t*t*(3.0-2.0*t);
    value[1] = r*t*(t-1.0);
    slope[0] = 6.0*t*(1.0-t)/rm;
    slope[1] = t*(3.0*t-2.0);
  }
  segment_stencil(s, n, 4, rm, rv);
  for (int i=0; i<4; i++){
    const double f = s->value[i], df = s->slope[i];
    s->value[i] = value[0]*f + value[1]*df;
    s->slope[i] = slope[0]*f + slope[1]*df;
  }
}

static inline double radial_origin(int n, double r, const double *rv,
                                   const double *yv, int derivative)
{
  struct radial_stencil s;
  origin_stencil(&s, n, 0, r, rv);
  return radial_sum(&s, yv, derivative);
}

static inline int radial_interval(int n, double r, const double *rv)
{
  int lo = 0, hi = n-1;
  while (hi-lo>1){
    int mid = lo+(hi-lo)/2;
    if (rv[mid]<r) lo = mid;
    else hi = mid;
  }
  return hi;
}

/* On the first momentum interval the PAO extrapolates the second
   segment, while a nonlocal projector uses the reflected first segment.
   Both use reflection below the mesh and vanish beyond the last knot. */
static inline double radial_momentum(int n, double k, const double *grid,
                                     const double *values, int projector)
{
  if (k>grid[n-1]) return 0.0;
  int m = radial_interval(n,k,grid);
  if (!projector && m==1 && k>=grid[0]) m = 2;
  struct radial_stencil s;
  segment_stencil(&s, n, m, k, grid);
  return radial_sum(&s, values, 0);
}

/* Stencil of a radial function of angular momentum l inside the last knot. */
static inline void table_stencil(struct radial_stencil *s, int n, int l,
                                 double r, const double *rv)
{
  if (r<rv[0]) origin_stencil(s, n, l, r, rv);
  else {
    int hi = radial_interval(n, r, rv);
    segment_stencil(s, n, hi<2 ? 2 : hi, r, rv);
  }
}

static inline double radial_table(int n, int l, double r, const double *rv,
                                  const double *yv, int derivative)
{
  struct radial_stencil s;
  table_stencil(&s, n, l, r, rv);
  return radial_sum(&s, yv, derivative);
}

/* Logarithmic tables store sample j at yv[j+1], with one ghost point
   at each end. Preserve the separate rounding of the two coordinates. */
static inline double radial_log(int n, double x, double r, const double *xv,
                                const double *yv, int derivative)
{
  double span = xv[n-1]-xv[0], scale = (n-1.0)/span;
  if (x<xv[0]) x = xv[0];
  if (x>xv[n-1]) x = xv[n-1];
  double t = derivative ? (x-xv[0])*scale : (n-1.0)*(x-xv[0])/span;
  if (t>=n-1 || x==xv[n-1]) t = n-1;
  int i = t==n-1 ? n-2 : (int)floor(t);
  double dt = t-i;
  const double *y = yv+i;
  double cubic = y[3]-y[0]-3.0*(y[2]-y[1]);
  if (derivative)
    return 0.5*((3.0*cubic*dt + 2.0*(-y[3]+4.0*y[2]-5.0*y[1]+2.0*y[0]))*dt
                +(y[2]-y[0]))*scale/r;
  return 0.5*((cubic*dt-y[3]+4.0*y[2]-5.0*y[1]+2.0*y[0])*dt
              +(y[2]-y[0]))*dt + y[1];
}

#endif
