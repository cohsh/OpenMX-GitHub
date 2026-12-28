#ifndef OPENMX_EH0_H
#define OPENMX_EH0_H

#include "force_density.h"

/* Local contributions live only from stress to energy in one DFT step.
   Apply them after the core term has initialized the energy decomposition. */
typedef struct {
  double energy, gradient[3];
} EH0Atom;

void Evaluate_EH0(int initialize, EH0Atom *atoms, StressPart *stress);
double Stress_With_EH0(double *****h0, double ******nl, double *****olp,
                       double *****dm, double *****edm, const double *vna, EH0Atom *atoms);
double Total_Energy_With_EH0(int step, double energy[], const EH0Atom *atoms);

#endif
