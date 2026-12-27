#ifndef OPENMX_PULAY_H
#define OPENMX_PULAY_H

enum Pulay_Method {
  PULAY_STANDARD,
  PULAY_GR,
  PULAY_HAMILTONIAN
};

/* gram and coeff are zero-based. For m > 0, a return value of zero
   indicates that coeff contains the fallback weights. */
int Pulay_Coefficients(int m, double **gram, double *coeff,
                       enum Pulay_Method method);

/* The second Hamiltonian multisecant system has no sum constraint. */
void Pulay_Hamiltonian_Response(int m, double **matrix, double *rhs);

#endif
