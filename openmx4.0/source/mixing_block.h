#ifndef OPENMX_MIXING_BLOCK_H
#define OPENMX_MIXING_BLOCK_H

typedef struct {
  int atom, neighbor, rows, cols;
} OrbitalBlock;

/* Visit blocks in local atom order, starting with the on-site block. */
static inline int Next_Orbital_Block(OrbitalBlock *block, const int *orbitals)
{
  if (block->atom==0 || ++block->neighbor>FNAN[M2G[block->atom]]){
    if (++block->atom>Matomnum) return 0;
    block->neighbor = 0;
    block->rows = orbitals[WhatSpecies[M2G[block->atom]]];
  }
  int neighbor = natn[M2G[block->atom]][block->neighbor];
  block->cols = orbitals[WhatSpecies[neighbor]];
  return 1;
}

#endif
