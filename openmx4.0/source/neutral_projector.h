#ifndef OPENMX_NEUTRAL_PROJECTOR_H
#define OPENMX_NEUTRAL_PROJECTOR_H

#include "force_density.h"

/* Separable form of the neutral-atom potential in primitive orbitals.
   Each rank stores the overlaps between the projectors on its own atoms
   and the orbitals of all neighbors. The derivatives refer to the
   position of the orbital. */
int Neutral_Projectors(void);
void Allocate_Neutral_Overlaps(void);
void Free_Neutral_Overlaps(void);

/* One row per orbital of the neighbor, one column per projector. */
Type_DS_VNA *Neutral_Overlap(int derivative, int center, int neighbor);

/* Fill the blocks between different sites. The on-site integrals
   do not use the projectors. */
void Neutral_Matrix(double ****matrix);

/* A null tensor omits the strain derivative. */
void Neutral_Derivatives(ForceDensity density, int forces, double *tensor);

#endif
