#ifndef OPENMX_PAIR_BLOCKS_H
#define OPENMX_PAIR_BLOCKS_H

#include <stdio.h>

/* Matrix blocks between atoms and their neighbors, indexed by atom, neighbor
   and the orbitals of both. One allocation holds the tables and the values,
   which start at zero, so free() releases a matrix. */

/* A matrix for the atoms of this rank. */
double ****local_pair_blocks(void);

/* Collect the blocks of all atoms from their ranks on every rank. */
double ****gather_pair_blocks(double ****local);

/* Replace local matrices by their collected copies. */
void collect_pair_blocks(int parts, double ****blocks[]);

/* Index of the first orbital of each atom from 1 to atomnum in a matrix over all
   atoms, followed by the number of orbitals. */
int *orbital_offsets(void);

/* Write the blocks of all atoms in their global order on the host rank. The
   parts of each element are consecutive. */
void write_pair_blocks(FILE *file, int parts, double ****blocks[]);

#endif
