/* Independent checks of the public projector damping functions. */
#include <float.h>
#include <math.h>
#include <stdio.h>
#include "../source/openmx_common.h"

static int check_point(double rcut, double r)
{
  /* In the Bernstein basis the endpoint conditions directly prescribe
     the six coefficients (0, 0, 0, 1, 1, 1) for increasing t = rcut - r. */
  const long double t = fminl(1.0L, fmaxl(0.0L, (long double)rcut - r));
  const long double u = 1.0L - t;
  const long double value = t*t*t*(10*u*u + 5*t*u + t*t);
  const long double slope = -30*t*t*u*u;
  const double actual = dampingF(rcut, r);
  const double derivative = deri_dampingF(rcut, r);
  const double eps = (t == 0 || t == 1) ? 0.0 : DBL_EPSILON;
  if (!(fabsl(actual - value) <= 128*eps &&
        fabsl(derivative - slope) <= 512*eps)) {
    fprintf(stderr, "rcut=%g r=%.17g value=%.17g slope=%.17g\n",
            rcut, r, actual, derivative);
    return 1;
  }
  return 0;
}

int main(void)
{
  const double cutoffs[] = {3.5, 11.75};
  for (size_t k = 0; k < sizeof cutoffs / sizeof cutoffs[0]; ++k) {
    const double rc = cutoffs[k];
    for (int i = 0; i <= 97; ++i) {
      const double r = rc - i/97.0;
      if (check_point(rc, r)) return 1;
      if (i == 0 || i == 97) {
        if (check_point(rc, nextafter(r, -INFINITY)) ||
            check_point(rc, nextafter(r, INFINITY))) return 1;
      }
    }

    /* The centered sixth-order stencil differentiates a quintic exactly.
       These dyadic points keep every sample inside the transition and
       every weighted difference exactly representable in binary64. */
    const double h = 1.0/128;
    for (int i = 1; i < 32; ++i) {
      const double r = rc - i/32.0;
      double delta[4];
      for (int j = 1; j <= 3; ++j)
        delta[j] = dampingF(rc, r + j*h) - dampingF(rc, r - j*h);
      const double fd = (45*delta[1] - 9*delta[2] + delta[3])/(60*h);
      if (fd != deri_dampingF(rc, r)) {
        fprintf(stderr, "Finite difference failed at rcut=%g r=%.17g\n", rc, r);
        return 1;
      }
    }
  }
  return 0;
}
