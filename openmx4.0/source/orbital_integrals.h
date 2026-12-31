#ifndef OPENMX_ORBITAL_INTEGRALS_H
#define OPENMX_ORBITAL_INTEGRALS_H

/* Integrals over the real space grid between the orbitals i of the local atoms
   and the orbitals j of their neighbors. Each call allocates its matrices as
   local_pair_blocks() does, and free() releases them. */

/* <i|d/dr|j> for the three axes. */
void gradient_integrals(double ****blocks[3]);

/* <i|d^power|j> for the three components of the displacement d from the atom of i. */
void position_integrals(int power, double ****blocks[3]);

/* Real and imaginary parts of <i|exp(-iq.r)|j>. The phase vanishes at the
   atom of i or at the origin of the coordinates. */
void phase_integrals(const double q[3], int from_atom, double ****blocks[2]);

/* Integrate functions of a local atom with the orbitals of one neighbor. The
   table has a row of functions for each grid point of the atom. The result has
   a row of neighbor orbitals for each function. */
void integrate_neighbor(int rank, int atom, int h, int functions,
                        const double *table, double *result);

/* Matrix elements of the overlap and of d/dr between two sets of states. A
   state has the coefficients of all orbitals for each spin component, with a
   real and an imaginary part if they are complex. An element [b][a] of a result
   is <a|b>, <a|d/dx|b>, <a|d/dy|b> or <a|d/dz|b>. */
void state_integrals(int components, int complex_values, int states,
                     const double *left, const double *right, double *results[4]);

#endif
