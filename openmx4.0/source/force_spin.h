#ifndef OPENMX_FORCE_SPIN_H
#define OPENMX_FORCE_SPIN_H

#include <math.h>

/* Add an antisymmetric pair in the real spherical harmonic basis.
   Retain the two successive additions to the running sum. */
static inline double angular_pair(double sum, double weight, const double *a,
                                  const double *b, int i, int j)
{
  sum += weight*a[i]*b[j];
  return sum - weight*a[j]*b[i];
}

/* One Cartesian derivative of the real-harmonic spin-orbit matrix.
   The orbital order follows the s, p, d and f projectors in OpenMX.
   The opposite j channel has the opposite angular sign. */
static inline void spin_angular(dcomplex sum[3][3], int d, int l, double energy,
                                double sign, const double *a, const double *b, int spinor)
{
  double x = 0.0, y = 0.0, z = 0.0;
  double t = energy/(2*l+1);
  if (l==1){
    z = angular_pair(z, t, a, b, 0, 1);
    if (spinor){
      x = angular_pair(x, t, a, b, 0, 2);
      y = angular_pair(y, -t, a, b, 1, 2);
    }
  }
  else if (l==2){
    z = angular_pair(z, 2.0*energy/5.0, a, b, 1, 2);
    z = angular_pair(z, t, a, b, 3, 4);
    if (spinor){
      double r = sqrt(3.0)*t;
      x = angular_pair(x, -r, a, b, 0, 3);
      x = angular_pair(x, t, a, b, 1, 3);
      x = angular_pair(x, t, a, b, 2, 4);
      y = angular_pair(y, r, a, b, 0, 4);
      y = angular_pair(y, t, a, b, 1, 4);
      y = angular_pair(y, -t, a, b, 2, 3);
    }
  }
  else if (l==3){
    z = angular_pair(z, t, a, b, 1, 2);
    z = angular_pair(z, 2.0*energy/7.0, a, b, 3, 4);
    z = angular_pair(z, 3.0*energy/7.0, a, b, 5, 6);
    if (spinor){
      double u = sqrt(6.0)*t, v = sqrt(2.5)*t, w = sqrt(1.5)*t;
      x = angular_pair(x, -u, a, b, 0, 1);
      x = angular_pair(x, -v, a, b, 1, 3);
      x = angular_pair(x, -v, a, b, 2, 4);
      x = angular_pair(x, -w, a, b, 3, 5);
      x = angular_pair(x, -w, a, b, 4, 6);
      y = angular_pair(y, u, a, b, 0, 2);
      y = angular_pair(y, v, a, b, 1, 4);
      y = angular_pair(y, -v, a, b, 2, 3);
      y = angular_pair(y, w, a, b, 3, 6);
      y = angular_pair(y, -w, a, b, 4, 5);
    }
  }
  sum[2][d].r += sign*x;
  sum[2][d].i += sign*y;
  sum[0][d].i -= sign*z;
  sum[1][d].i += sign*z;
}

#endif
