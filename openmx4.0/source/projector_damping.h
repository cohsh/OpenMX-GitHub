#ifndef OPENMX_PROJECTOR_DAMPING_H
#define OPENMX_PROJECTOR_DAMPING_H

typedef struct {
  double value;
  double derivative;
} ProjectorDamping;

/* For x = r - rcut the quintic and its first two derivatives vanish at
   x = 0. Matching (p, p', p'') = (1, 0, 0) at x = -1 then fixes the
   coefficients of x^3, x^4 and x^5. Keep the original evaluation order. */
static inline ProjectorDamping projector_damping(double rcut, double r)
{
  const double c3 = -10.0, c4 = -15.0, c5 = -6.0;
  if (rcut < r) return (ProjectorDamping){0.0, 0.0};
  if (r < rcut - 1.0) return (ProjectorDamping){1.0, 0.0};

  const double x = r - rcut;
  const double x2 = x*x;
  const double x3 = x2*x;
  const double x4 = x*x3;
  const double x5 = x*x4;
  return (ProjectorDamping){
    c3*x3 + c4*x4 + c5*x5,
    3.0*c3*x2 + 4.0*c4*x3 + 5.0*c5*x4
  };
}

#endif
