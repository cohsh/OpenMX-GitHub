#ifndef OPENMX_DOS_INTEGRAL_H
#define OPENMX_DOS_INTEGRAL_H

#include <math.h>

/* Integrate a density in states/eV on a uniform mesh with spacing in eV.
   Use separate input and output arrays. The lower bound has zero area. */
static inline int OpenMX_DOS_Integral(int n, double step_ev,
                                      const double *density, double *integral)
{
  if (n<1 || !density || !integral || !isfinite(step_ev) || step_ev<=0.0)
    return 0;

  for (int q=0; q<n; q++){
    if (!isfinite(density[q])) return 0;
    if (q==0) integral[q] = 0.0;
    else if (q==1)
      integral[q] = 0.5*step_ev*(density[0]+density[1]);
    else if (q%2==0){
      /* Composite Simpson rule, adding a complete pair of intervals. */
      integral[q] = integral[q-2]
                  + step_ev*(density[q-2]+4.0*density[q-1]+density[q])/3.0;
    }
    else {
      /* Integrate the quadratic through the last three samples over
         the final interval only, leaving the preceding pairs intact. */
      integral[q] = integral[q-1]
                  + step_ev*(-density[q-2]+8.0*density[q-1]+5.0*density[q])/12.0;
    }
    if (!isfinite(integral[q])) return 0;
  }
  return 1;
}

#endif
