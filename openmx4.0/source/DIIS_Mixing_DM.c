/**********************************************************************
  DIIS_Mixing_DM.c:

     DIIS_Mixing_DM.c is a subroutine to achieve self-consistent field
     using the direct inversion in the iterative subspace.

  Log of DIIS_Mixing_DM.c:

     22/Nov/2001  Released by T.Ozaki

***********************************************************************/

#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "openmx_common.h"
#include "pulay.h"
#include "mixing_weight.h"
#include "mixing_block.h"

void DIIS_Mixing_DM(int SCF_iter, double ******ResidualDM, double ******iResidualDM)
{
  Pulay_Mixing_DM(SCF_iter, ResidualDM, iResidualDM, DM_DIIS);
}

/* Both element-wise passes use contracted orbitals in the same order. */
#define FOR_DM_ELEMENT(spins) \
  for (int s=0; s<(spins); s++) \
    for (OrbitalBlock block={0}; Next_Orbital_Block(&block, Spe_Total_CNO); ) \
      for (int i=0; i<block.rows; i++) \
        for (int j=0; j<block.cols; j++)

/* Store the current residual. On a prediction step, also retain the
   unmixed density. Only ADIIS maintains a Hamiltonian history here. */
static void record_residual(int spins, double *****current, double *****previous,
                            double *****residual, double *****prediction,
                            int h_history)
{
  int k;
  FOR_DM_ELEMENT(spins){
    const int a = block.atom, h = block.neighbor;
    double value = current[s][a][h][i][j];
    residual[s][a][h][i][j] = value - previous[s][a][h][i][j];
    if (prediction) prediction[s][a][h][i][j] = value;
    if (h_history){
      for (k=h_history; k>1; k--){
        HisH1[k][s][a][h][i][j] = HisH1[k-1][s][a][h][i][j];
      }
      HisH1[1][s][a][h][i][j] = H[s][a][h][i][j];
    }
  }
}

/* Local inner products use the contracted orbitals. ADIIS supplies the
   reference matrices for its differences. DIIS includes the imaginary
   components of the first two spin channels when applicable. */
static double dm_product(double *****left, double *****right,
                         double *****left_ref, double *****right_ref,
                         double *****imag_left, double *****imag_right)
{
  int s, i, j;
  double sum = 0.0;
  for (s=0; s<=SpinP_switch; s++){
    OrbitalBlock block = {0};
    while (Next_Orbital_Block(&block, Spe_Total_CNO)){
      const int a = block.atom, h = block.neighbor;
      for (i=0; i<block.rows; i++){
        const double *x = left[s][a][h][i], *y = right[s][a][h][i];
        const double *x0 = left_ref ? left_ref[s][a][h][i] : NULL;
        const double *y0 = right_ref ? right_ref[s][a][h][i] : NULL;
        for (j=0; j<block.cols; j++){
          double u = x0 ? x[j]-x0[j] : x[j];
          double v = y0 ? y[j]-y0[j] : y[j];
          sum += u*v;
        }
      }
      if (imag_left && s<2){
        for (i=0; i<block.rows; i++){
          const double *x = imag_left[s][a][h][i];
          const double *y = imag_right[s][a][h][i];
          for (j=0; j<block.cols; j++) sum += x[j]*y[j];
        }
      }
    }
  }
  return sum;
}

/* Pack the upper triangle followed, for ADIIS, by all linear and
   quadratic ARH terms. Each row is owned by one OpenMP thread. */
static void collect_products(int m, double ******r, double ******ir,
                             double *packed, double *arh, size_t count)
{
  int i;
#pragma omp parallel for schedule(static,1) if(m>1)
  for (i=0; i<m; i++){
    int j;
    size_t pos = (size_t)i*(2*(size_t)m+1-i)/2;
    for (j=i; j<m; j++){
      packed[pos++] = dm_product(r[i], r[j], NULL, NULL,
                                 ir ? ir[i] : NULL, ir ? ir[j] : NULL);
    }
    if (arh){
      arh[i] = dm_product(DM[i+1], H, DM[1], NULL, NULL, NULL);
      for (j=0; j<m; j++){
        arh[m+(size_t)i*m+j] = dm_product(DM[i+1], HisH1[j+1],
                                          DM[1], HisH1[1], NULL, NULL);
      }
    }
  }

  /* MPI's count argument is an int. */
  while (count>0){
    int block = count>INT_MAX ? INT_MAX : (int)count;
    MPI_Allreduce(MPI_IN_PLACE, packed, block, MPI_DOUBLE, MPI_SUM, mpi_comm_level1);
    packed += block;
    count -= block;
  }
}

/* Finish both sums before overwriting the history of this element.
   A GR prediction occupies index zero and is never shifted into R[1]. */
static void update_density(int spins, double ******density, double ******residual,
                           double *****prediction, int m, int slide,
                           const double *density_weights,
                           const double *residual_weights, double correction)
{
  int k;
  int first = prediction ? 0 : 1;

  FOR_DM_ELEMENT(spins){
    const int a = block.atom, h = block.neighbor;
    double value = 0.0, delta = 0.0;
    for (k=0; k<m; k++){
      int index = first+k;
      double *****d = index==0 ? prediction : density[index];
      value += density_weights[k]*d[s][a][h][i][j];
      delta += residual_weights[k]*residual[index][s][a][h][i][j];
    }
    for (k=slide; k>1; k--){
      density[k][s][a][h][i][j] = density[k-1][s][a][h][i][j];
      residual[k][s][a][h][i][j] = residual[k-1][s][a][h][i][j];
    }
    value += correction*delta;
    density[0][s][a][h][i][j] = value;
    density[1][s][a][h][i][j] = value;
  }
}

/* Common density matrix update for DIIS, ADIIS and GR-Pulay. */
void Pulay_Mixing_DM(int step, double ******residual, double ******imaginary,
                     enum DM_Pulay_Method method)
{
  int gr = method==DM_GR_PULAY, adiis = method==DM_ADIIS;
  int complex_dm = !gr && SpinP_switch==3 &&
    (SO_switch==1 || Hub_U_switch==1 || Constraint_NCS_switch>=1 ||
     Zeeman_NCS_switch==1 || Zeeman_NCO_switch==1);
  int history, slide, m, i, j;
  size_t triangle, count, pos;
  double *packed, *arh, **gram, *work, *coeff, *weights, correction;

  /* Simple_Mixing_DM already writes the residual and density at index 2. */
  if (!adiis && step<=2){
    Simple_Mixing_DM(0, step==1 ? 1.0 : Mixing_weight,
                     DM[0], DM[1], DM[2], iDM[0], iDM[1], iDM[2],
                     residual[2], imaginary[2]);
    return;
  }

  if (gr && step%2==1){
    record_residual(SpinP_switch+1, DM[0], DM[1], residual[1], PDM, 0);
    return;
  }
  history = gr ? step/2 : step-1;
  if (history>Num_Mixing_pDM) history = Num_Mixing_pDM;
  slide = history + (history<Num_Mixing_pDM);
  m = history + gr;

  record_residual(SpinP_switch+1, DM[0], gr ? PDM : DM[1], residual[gr ? 0 : 1],
                  NULL, adiis ? history : 0);
  /* ADIIS also updates the imaginary density, although only its real
     residual contributes to the metric. */
  if (complex_dm)
    record_residual(2, iDM[0], iDM[1], imaginary[1], NULL, 0);

  /* The largest workspace has at most 3*m*(m+2) doubles. */
  if (m<1 || (size_t)m>SIZE_MAX/sizeof(double)/3/((size_t)m+2)){
    fprintf(stderr, "Invalid Pulay history size %d\n", m);
    MPI_Abort(mpi_comm_level1, EXIT_FAILURE);
    return;
  }

  triangle = (size_t)m*(m+1)/2;
  count = triangle + (adiis ? (size_t)m*(m+1) : 0);
  /* Work holds the Gram matrix and is reused by the ARH optimizer. */
  packed = malloc(sizeof(*packed)*(count + (size_t)m*(m + (adiis ? 4u : 1u))));
  gram = malloc(sizeof(*gram)*m);
  if (!packed || !gram){
    free(packed);
    free(gram);
    fprintf(stderr, "Cannot allocate Pulay history workspace\n");
    MPI_Abort(mpi_comm_level1, EXIT_FAILURE);
    return;
  }
  arh = adiis ? packed+triangle : NULL;
  work = packed+count;
  coeff = work+(size_t)m*m+(adiis ? 2*m : 0);
  weights = adiis ? coeff+m : coeff;
  collect_products(m, gr ? residual : residual+1,
                   complex_dm && !adiis ? imaginary+1 : NULL, packed, arh, count);

  pos = 0;
  for (i=0; i<m; i++) gram[i] = work+(size_t)i*m;
  for (i=0; i<m; i++){
    for (j=i; j<m; j++){
      gram[i][j] = packed[pos++];
      if (j!=i) gram[j][i] = gram[i][j];
    }
  }
  NormRD[0] = gram[0][0];
  Pulay_Coefficients(m, gram, coeff, gr ? PULAY_GR : PULAY_STANDARD);
  if (adiis) ADIIS_Weights(m, arh, weights, work);

  correction = gr ? GR_Pulay_Weight(NormRD[0]) : DIIS_Correction(NormRD[0]);
  update_density(SpinP_switch+1, DM, residual, gr ? PDM : NULL,
                 m, slide, weights, coeff, correction);
  if (complex_dm)
    update_density(2, iDM, imaginary, NULL, m, slide, weights, coeff, correction);

  free(gram);
  free(packed);
}
