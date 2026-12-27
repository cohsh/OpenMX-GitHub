/**********************************************************************
  ADIIS_Mixing_DM.c:

  ADIIS_Mixing_DM.c is a subroutine to achieve self-consistent field
  using Augmented Roothaan-Hall (ARH) energy function + 
  the direct inversion in the iterative subspace (DIIS).

  Log of ADIIS_Mixing_DM.c:

     03/Apr./2014  Released by T.Ozaki

***********************************************************************/

#include <stdio.h>
#include "openmx_common.h"

void ADIIS_Mixing_DM(int SCF_iter, double ******ResidualDM, double ******iResidualDM)
{
  Pulay_Mixing_DM(SCF_iter, ResidualDM, iResidualDM, DM_ADIIS);
}

/* The first m entries are <Di-D1|H1>. The remaining m by m entries
   are <Di-D1|Hj-H1> in row order. The latter need not be symmetric.
   Reuse the Gram matrix workspace for dc/dt, t and the gradient. */
void ADIIS_Weights(int m, const double *terms, double *coeff, double *work)
{
  const double *quadratic = terms + m;
  double *t = work + (size_t)m*m;
  double *gradient = t + m;
  int i, j, k, step;

  for (i=0; i<m; i++) t[i] = 1.0/(i+1);

  /* Keep the original 299 updates and the final normalization. */
  for (step=0; step<300; step++){
    double norm = 0.0;
    for (i=0; i<m; i++) norm += t[i]*t[i];
    for (i=0; i<m; i++) coeff[i] = t[i]*t[i]/norm;
    if (step==299) break;

    for (i=0; i<m; i++){
      for (j=0; j<m; j++){
        double cubic = t[i]*t[i]*t[j];
        work[(size_t)i*m+j] = (i==j ? 2.0*(t[i]*norm-cubic) : -2.0*cubic)
                             /(norm*norm);
      }
    }

    for (k=0; k<m; k++){
      double value = 0.0;
      for (i=0; i<m; i++) value += work[(size_t)i*m+k]*terms[i];
      for (i=0; i<m; i++){
        for (j=0; j<m; j++){
          value += 0.5*(work[(size_t)i*m+k]*coeff[j] + coeff[i]*work[(size_t)j*m+k])
                   *quadratic[(size_t)i*m+j];
        }
      }
      gradient[k] = value;
    }
    for (i=0; i<m; i++) t[i] -= 10.0*gradient[i];
  }
}
