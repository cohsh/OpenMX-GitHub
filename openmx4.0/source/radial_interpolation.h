#ifndef OPENMX_RADIAL_INTERPOLATION_H
#define OPENMX_RADIAL_INTERPOLATION_H

#include <math.h>

/* OpenMX cubic interpolation on a nonuniform radial mesh. Reflect a missing
   neighbor at either endpoint without reading past the table. */
static inline double radial_segment(int n, int m, double r, const double *rv,
                                    const double *yv, int derivative)
{
  double h2 = rv[m]-rv[m-1], f2 = yv[m-1], f3 = yv[m];
  double h1 = m==1 ? -(h2+(rv[2]-rv[1])) : rv[m-1]-rv[m-2];
  double f1 = m==1 ? yv[2] : yv[m-2];
  double h3 = m==n-1 ? -(h1+h2) : rv[m+1]-rv[m];
  double f4 = m==n-1 ? f1 : yv[m+1];
  double g1 = ((f3-f2)*h1/h2 + (f2-f1)*h2/h1)/(h1+h2);
  double g2 = ((f4-f3)*h2/h3 + (f3-f2)*h3/h2)/(h2+h3);
  double y1 = (r-rv[m-1])/h2, y2 = (r-rv[m])/h2;
  double left = 3.0*f2 + h2*g1 + (2.0*f2 + h2*g1)*y2;
  double right = 3.0*f3 - h2*g2 - (2.0*f3 - h2*g2)*y1;
  if (derivative)
    return 2.0*y2/h2*left + y2*y2*(2.0*f2 + h2*g1)/h2
         + 2.0*y1/h2*right - y1*y1*(2.0*f3 - h2*g2)/h2;
  return y2*y2*left + y1*y1*right;
}

/* Match the value and slope at mesh index four to an even quadratic. */
static inline double radial_origin(int n, double r, const double *rv,
                                   const double *yv, int derivative)
{
  const double rm = rv[4];
  double a = 0.5*radial_segment(n, 4, rm, rv, yv, 1)/rm;
  if (derivative) return 2.0*a*r;
  double b = radial_segment(n, 4, rm, rv, yv, 0) - a*rm*rm;
  return a*r*r + b;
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
  return radial_segment(n,m,k,grid,values,0);
}

static inline double radial_table(int n, double r, const double *rv,
                                  const double *yv, int derivative)
{
  if (r<rv[0]) return radial_origin(n, r, rv, yv, derivative);
  int hi = radial_interval(n,r,rv);
  return radial_segment(n, hi<2 ? 2 : hi, r, rv, yv, derivative);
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
