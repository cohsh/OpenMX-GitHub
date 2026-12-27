#ifndef OPENMX_FORCE_PROJECTOR_H
#define OPENMX_FORCE_PROJECTOR_H

#include "force_density.h"

typedef enum {
  NEUTRAL_PROJECTOR, NONLOCAL_PROJECTOR, CORE_PROJECTOR
} ProjectorKind;

/* A null tensor selects atomic forces. */
void Projector_Derivatives(ProjectorKind kind, ForceDensity density, double *tensor);
void Core_Gradient(int center, int atom, int h, int q, double *****overlap,
                   SpinOrbitalBlock x, SpinOrbitalBlock y, SpinOrbitalBlock z);

#endif
