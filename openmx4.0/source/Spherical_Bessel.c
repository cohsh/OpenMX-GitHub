/**********************************************************************
  Spherical_Bessel.c:

     Spherical_Bessel.c is a subroutine to calculate the spherical 
     Bessel functions and its derivative from 0 to lmax

  Log of Spherical_Bessel.c:

     08/Nov/2005  Released by T.Ozaki

***********************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "openmx_common.h"

/* Return j_0 through j_(lmax+1). Fourier transforms that need only
   values may omit the derivative array. */
void Spherical_Bessel(double x, int lmax, double *sb, double *dsb)
{
  if (!(x >= 0.0) || !isfinite(x) || lmax < 0 || lmax >= 30) {
    fprintf(stderr, "Invalid spherical Bessel arguments: x=%g lmax=%d\n", x, lmax);
    exit(EXIT_FAILURE);
  }

  const int last = lmax + 1;
  if (x < 1.0e-4) {
    /* The first omitted relative term is at most x^4/120. This also
       gives the limits at the origin without forming 1/x. */
    double leading = 1.0;
    for (int l = 0; l <= last; ++l) {
      sb[l] = leading * (1.0 - x*x / (2.0*(2*l+3)));
      leading *= x / (2*l+3);
    }
  }
  else {
    const double inv = 1.0 / x;
    const double j0 = sin(x) * inv;
    if (x >= 2.0*last) {
      /* Stay in the oscillatory region throughout the upward sweep. */
      sb[0] = j0;
      sb[1] = (j0 - cos(x)) * inv;
      for (int l = 1; l < last; ++l)
        sb[l+1] = (2*l+1)*inv*sb[l] - sb[l-1];
    }
    else {
      /* Miller recurrence. Both the order and x are bounded here.
         Keep only the two most recent terms above the requested range. */
      int start = lmax + (int)(1.5*x) + 16;
      if (start < 32) start = 32;
      double next = 0.0, current = 1.0;
      for (int l = start; l > 0; --l) {
        double previous = (2*l+1)*inv*current - next;
        if (l-1 <= last) sb[l-1] = previous;
        next = current;
        current = previous;
      }
      /* Normalize away from the zeros of either low-order function. */
      const double scale = fabs(sb[0]) > fabs(sb[1])
                         ? j0 / sb[0] : (j0 - cos(x))*inv / sb[1];
      for (int l = 0; l <= last; ++l) sb[l] *= scale;
    }
  }

  if (dsb) {
    dsb[0] = -sb[1];
    for (int l = 1; l <= lmax; ++l)
      dsb[l] = (l*sb[l-1] - (l+1)*sb[l+1]) / (2*l+1);
  }
}
