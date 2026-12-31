#ifndef OPENMX_BASIS_FUNCTIONS_H
#define OPENMX_BASIS_FUNCTIONS_H

/* Evaluate the basis functions of a species at a point relative to the atom.
   The contraction coefficients of an atom select contracted functions, and
   NULL selects the primitive ones. */
void basis_values(int species, double **contraction, const double point[3],
                  double *chi);

/* Put the values in chi[0] and the derivatives with respect to the point in
   chi[1..3]. The derivatives with respect to the atom have the opposite sign. */
void basis_gradients(int species, double **contraction, const double point[3],
                     double **chi);

/* Real spherical harmonics up to a degree in the direction of a point. Those
   of degree l start at l*l and have the order of the basis functions. */
void real_harmonics(int degree, const double point[3], double *values);

#endif
