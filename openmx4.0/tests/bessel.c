/* Project a plane wave and its x derivative onto Legendre polynomials.
   This reference uses no recurrence in the spherical Bessel functions. */
#include <math.h>
#include <stdio.h>
#include "../source/openmx_common.h"

enum { points = 256, highest = 29 };

static int check(double x, int limit, const double *node, const double *weight)
{
  double value[highest+2], slope[highest+1], only[highest+2];
  for (int l = 0; l <= limit+1; ++l) value[l] = only[l] = NAN;
  for (int l = 0; l <= limit; ++l) slope[l] = NAN;
  Spherical_Bessel(x, limit, value, slope);
  Spherical_Bessel(x, limit, only, NULL);
  if (x > 0 && x < 1e-8 && !(fabs(value[1]/x - 1.0/3.0) < 1e-15)) {
    fprintf(stderr, "Incorrect small-argument limit of j1(x)/x at x=%g\n", x);
    return 1;
  }
  for (int l = 0; l <= limit+1; ++l) {
    double ref = 0.0, deriv = 0.0;
    for (int i = 0; i < points; ++i) {
      double p[2];
      Associated_Legendre(l, 0, node[i], p);
      const double phase = x*node[i] - (l%4)*(PI/2);
      const double factor = 0.5*weight[i]*p[0];
      ref += factor*cos(phase);
      deriv -= factor*node[i]*sin(phase);
    }
    if (!(fabs(value[l]-ref) < 1e-12 && only[l] == value[l] &&
          (l > limit || fabs(slope[l]-deriv) < 1e-12))) {
      fprintf(stderr, "Bessel projection failed at x=%.17g l=%d limit=%d\n", x, l, limit);
      return 1;
    }
  }
  return 0;
}

int main(void)
{
  double node[points+1], weight[points+1];
  int count = 0, flag = 0;
  Gauss_Legendre(points, node, weight, &count, &flag);
  for (int l = 0; l <= highest; ++l) {
    const double edge = 2.0*(l+1);
    const double x[] = {0, 1e-100, nextafter(1e-4, 0), 1e-4, 0.1, PI,
                        4.493409457909064, nextafter(edge, 0), edge, 256};
    for (size_t i = 0; i < sizeof x / sizeof x[0]; ++i)
      if (check(x[i], l, node, weight)) return 1;
  }
  return 0;
}
