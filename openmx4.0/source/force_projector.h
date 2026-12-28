#ifndef OPENMX_FORCE_PROJECTOR_H
#define OPENMX_FORCE_PROJECTOR_H

#include "force_density.h"

typedef enum {
  NEUTRAL_PROJECTOR, NONLOCAL_PROJECTOR, CORE_PROJECTOR
} ProjectorKind;

typedef struct {
  ProjectorKind kind;
  Type_DS_VNA *****neutral;
  double ******nonlocal;
  int primitive;
} ProjectorSource;

typedef struct {
  ProjectorSource source;
  int count, *atoms, *neighbors;
  double *****real;
  void (*multiply)(int, int, int, int, int, int, int, SpinOrbitalBlock);
} ProjectorMatrix;

void Assemble_Projector_Matrix(ProjectorMatrix matrix, int rank, int size,
                               double *remote, double *local);

/* The spin-dependent operators need no further two-center integrals. */
void Finish_Spin_Projector(ProjectorMatrix matrix, int rank, int size,
                           int timed, double *remote, double *local);

/* The SCF driver may pass a single stack-owned tensor from Force to Stress.
   The standalone entry points do not retain state between calls. */
double Force_With_VNA(double *****h0, double ******nl, double *****olp,
                      double *****dm, double *****edm, double *vna);
double Stress_With_VNA(double *****h0, double ******nl, double *****olp,
                       double *****dm, double *****edm, const double *vna);

/* Retain the five-argument standalone interfaces. */
#define OPENMX_STANDALONE_DERIVATIVE(name) \
  double name(double *****h0, double ******nl, double *****olp, \
              double *****dm, double *****edm) \
  { \
    return name ## _With_VNA(h0,nl,olp,dm,edm,NULL); \
  }

void Projector_Derivatives(ProjectorKind kind, ForceDensity density, double *tensor);
void Neutral_Force(ForceDensity density, double *tensor);
void Core_Gradient(int center, int atom, int h, int q, double *****overlap,
                   SpinOrbitalBlock x, SpinOrbitalBlock y, SpinOrbitalBlock z);

#endif
