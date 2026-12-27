#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "mpi.h"
#include "openmx_common.h"
#include "pulay.h"
#include "mixing_block.h"
#include "mixing_weight.h"

enum HamiltonianMethod { DIIS_H, ONE_SHOT_HESSIAN, MULTISECANT };
enum HistoryUpdate { SAVE_RESIDUAL, SAVE_HAMILTONIAN, MIX_HAMILTONIAN };

static void Simple_Mixing_H(int SCF_iter);
static void Pulay_Mixing_H(int SCF_iter, enum HamiltonianMethod method);

double Mixing_H(int MD_iter, int SCF_iter, int SCF_iter0)
{
  double start, end;
  (void)MD_iter;
  MPI_Barrier(mpi_comm_level1);
  dtime(&start);

  if (SCF_iter<=1 || SCF_iter<Pulay_SCF || Mixing_switch!=5) Simple_Mixing_H(SCF_iter);
  else Pulay_Mixing_H(SCF_iter, DIIS_H);

  if (SCF_iter0==1) NormRD[0] = 1.0;

  MPI_Barrier(mpi_comm_level1);
  dtime(&end);
  return end - start;
}

/* Noncollinear mixing includes four components of H followed by three
   components of iHNL. The two arrays have separate histories. */
static int component_count(void)
{
  return SpinP_switch==3 ? 7 : SpinP_switch+1;
}

typedef struct {
  int spin;
  double ****current;
  double ******history, ******residual;
} Component;

static Component component(int c)
{
  Component part;
  part.spin = c<4 ? c : c-4;
  part.current = (c<4 ? H : iHNL)[part.spin];
  part.history = c<4 ? HisH1 : HisH2;
  /* Density matrix mixing allocates only the Hamiltonian history. */
  part.residual = Mixing_switch==5 ? (c<4 ? ResidualH1 : ResidualH2) : NULL;
  return part;
}

#define FOR_HAMILTONIAN_ROW(block, i) \
  for (OrbitalBlock block={0}; Next_Orbital_Block(&block, Spe_Total_NO); ) \
    for (int i=0; i<block.rows; i++)

static void update_history(int last, enum HistoryUpdate update, double w1)
{
  const double w2 = 1.0 - w1;
  for (int c=0; c<component_count(); c++){
    Component part = component(c);
    const int spin = part.spin;
    double ******target = update==SAVE_RESIDUAL ? part.residual : part.history;

    for (int m=last; m>=0; m--){
      FOR_HAMILTONIAN_ROW(block, i){
        const int a = block.atom, b = block.neighbor;
        double *dest = target[m][spin][a][b][i];
        if (m>0){
          const double *src = target[m-1][spin][a][b][i];
          for (int j=0; j<block.cols; j++) dest[j] = src[j];
        }
        else {
          double *h = part.current[a][b][i];
          for (int j=0; j<block.cols; j++){
            if (update==MIX_HAMILTONIAN){
              h[j] = w2*part.history[1][spin][a][b][i][j] + w1*h[j];
            }
            dest[j] = update==SAVE_RESIDUAL ? h[j]-part.history[0][spin][a][b][i][j] : h[j];
          }
        }
      }
    }
  }
}

static void *history_alloc(size_t bytes)
{
  void *p = malloc(bytes);
  if (!p && bytes){
    fprintf(stderr, "Cannot allocate Hamiltonian mixing workspace.\n");
    MPI_Abort(mpi_comm_level1, EXIT_FAILURE);
    exit(EXIT_FAILURE);
  }
  return p;
}

static double **hamiltonian_metric(void)
{
  double **metric = history_alloc(sizeof(*metric)*(Matomnum+1));
  for (int a=1; a<=Matomnum; a++){
    const int rows = Spe_Total_NO[WhatSpecies[M2G[a]]];
    metric[a] = history_alloc(sizeof(**metric)*rows);
    for (int i=0; i<rows; i++){
      double d = fabs(HisH1[0][0][a][0][i][i]-ChemP);
      metric[a][i] = 5.0/(d*d+5.0);
    }
  }
  return metric;
}

enum Product { RESIDUAL_GRAM, SECANT_NORMS, SECANT_MATRIX, SECANT_PROJECTION };

static inline double difference(double ******values, int m, int spin,
                                int a, int b, int i, int j)
{
  return values[m][spin][a][b][i][j] - values[m+1][spin][a][b][i][j];
}

/* Preserve the reduction order. Collinear spin is the outermost index,
   whereas noncollinear components are summed at each orbital pair. */
static double inner_product(enum Product product, int m, int n, double **metric,
                            double al, double *yy)
{
  double sum = 0.0, sum_yy = 0.0, total;
  const int width = SpinP_switch==3 ? component_count() : 1;
  for (int first=0; first<component_count(); first+=width){
    Component parts[7];
    for (int c=0; c<width; c++) parts[c] = component(first+c);
    FOR_HAMILTONIAN_ROW(block, i){
      const int a = block.atom, b = block.neighbor;
      const double weight = metric ? metric[a][i] : 1.0;
      for (int j=0; j<block.cols; j++){
        for (int c=0; c<width; c++){
          int spin = parts[c].spin;
          double ******residual = parts[c].residual;
          if (product==RESIDUAL_GRAM){
            double x = residual[m][spin][a][b][i][j];
            double z = residual[n][spin][a][b][i][j];
            sum += metric ? weight*x*z : x*z;
          }
          else {
            double s = difference(parts[c].history, m, spin, a, b, i, j);
            double y = difference(residual, m, spin, a, b, i, j);
            if (product==SECANT_NORMS){
              sum += s*y;
              sum_yy += y*y;
            }
            else {
              double r = s - al*y;
              double z = product==SECANT_MATRIX ? difference(residual, n, spin, a, b, i, j)
                                                 : residual[n][spin][a][b][i][j];
              sum += r*z;
            }
          }
        }
      }
    }
  }
  MPI_Allreduce(&sum, &total, 1, MPI_DOUBLE, MPI_SUM, mpi_comm_level1);
  if (product==SECANT_NORMS)
    MPI_Allreduce(&sum_yy, yy, 1, MPI_DOUBLE, MPI_SUM, mpi_comm_level1);
  return total;
}

enum Combination { OPTIMAL_RESIDUAL, MIXED_HAMILTONIAN };

/* Form the same linear combination of past residuals or Hamiltonians.
   The multisecant correction is applied to each Hamiltonian term. */
static void combine_history(enum Combination quantity, enum HamiltonianMethod method,
                            int dim, int slot, const double *coes, const double *response,
                            double al, double be)
{
  const double alpha = DIIS_Correction(NormRD[0]);
  for (int c=0; c<component_count(); c++){
    Component part = component(c);
    double ******values = quantity==OPTIMAL_RESIDUAL ? part.residual : part.history;
    int spin = part.spin;
    FOR_HAMILTONIAN_ROW(block, i){
      const int a = block.atom, b = block.neighbor;
      double *opt = part.residual[slot][spin][a][b][i];
      double *current = part.current[a][b][i];
      for (int j=0; j<block.cols; j++){
        double value = 0.0;
        for (int m=0; m<dim; m++){
          value += values[m][spin][a][b][i][j]*coes[m+1];
          if (quantity==MIXED_HAMILTONIAN && method==MULTISECANT){
            double s = difference(part.history, m, spin, a, b, i, j);
            double y = difference(part.residual, m, spin, a, b, i, j);
            double r = s - al*y;
            value -= r*response[m];
          }
        }
        if (quantity==OPTIMAL_RESIDUAL) opt[j] = value;
        else if (method==DIIS_H) current[j] = value + alpha*opt[j];
        else if (method==MULTISECANT) current[j] = value - al*opt[j];
        else {
          double s = difference(part.history, 0, spin, a, b, i, j);
          double y = difference(part.residual, 0, spin, a, b, i, j);
          current[j] = value - alpha*(al*opt[j] + (s-al*y)*be);
        }
      }
    }
  }
}

static void Pulay_Mixing_H(int SCF_iter, enum HamiltonianMethod method)
{
  const int dim = SCF_iter<=Num_Mixing_pDM ? SCF_iter-1 : Num_Mixing_pDM;
  const int slot = method==MULTISECANT ? dim+1 : dim;
  double *coes = history_alloc(sizeof(*coes)*(dim+1));
  double **A = history_alloc(sizeof(*A)*dim);
  double *response = NULL;
  double al = 0.0, be = 0.0;
  for (int i=0; i<dim; i++){
    A[i] = history_alloc(sizeof(**A)*dim);
  }

  double **metric = method==DIIS_H ? hamiltonian_metric() : NULL;
  update_history(dim, SAVE_RESIDUAL, 0.0);
  for (int m=0; m<dim; m++){
    for (int n=0; n<=m; n++){
      A[m][n] = inner_product(RESIDUAL_GRAM, m, n, metric, 0.0, NULL);
      A[n][m] = A[m][n];
    }
  }
  NormRD[0] = A[0][0]/(double)atomnum;
  Pulay_Coefficients(dim, A, coes+1, PULAY_HAMILTONIAN);
  combine_history(OPTIMAL_RESIDUAL, method, dim, slot, coes, NULL, 0.0, 0.0);

  if (method!=DIIS_H){
    double yy;
    double sy = inner_product(SECANT_NORMS, 0, 0, NULL, 0.0, &yy);
    if (isfinite(sy) && isfinite(yy) && yy>0.0) al = sy/yy - 0.2;
    else method = DIIS_H;
    if (!isfinite(al) || !isfinite(sy-al*yy) || sy-al*yy==0.0) method = DIIS_H;
    if (method==ONE_SHOT_HESSIAN){
      be = 1.0/(sy-al*yy);
      be = inner_product(SECANT_PROJECTION, 0, slot, NULL, al, NULL)*be;
    }
    else if (method==MULTISECANT){
      response = history_alloc(sizeof(*response)*dim);
      for (int m=0; m<dim; m++){
        for (int n=0; n<dim; n++){
          A[m][n] = inner_product(SECANT_MATRIX, m, n, NULL, al, NULL);
        }
      }
      for (int m=0; m<dim; m++){
        response[m] = inner_product(SECANT_PROJECTION, m, slot, NULL, al, NULL);
      }
      Pulay_Hamiltonian_Response(dim, A, response);
    }
  }

  combine_history(MIXED_HAMILTONIAN, method, dim, slot, coes, response, al, be);
  update_history(dim, SAVE_HAMILTONIAN, 0.0);

  if (metric){
    for (int a=1; a<=Matomnum; a++) free(metric[a]);
    free(metric);
  }
  if (response) free(response);
  for (int i=0; i<dim; i++) free(A[i]);
  free(A);
  free(coes);
}

static void Simple_Mixing_H(int SCF_iter)
{
  int m,Mc_AN,Gc_AN,Cwan,spin,dim;
  int i,j,h_AN,Gh_AN,Hwan,ian,jan,n;
  double My_Norm,Norm;
  double d0,d1,d2,d3,d;
  const double limit = Mixing_Weight_Limit();

  /* determination of dim */

  if (SCF_iter<Num_Mixing_pDM) dim = SCF_iter;
  else                         dim = Num_Mixing_pDM;

  if (Mixing_switch!=1 && Mixing_switch!=6){
    update_history(dim-1, SAVE_RESIDUAL, 0.0);
  }

  /****************************************************
              calculation of NormRH
  ****************************************************/

  My_Norm = 0.0;

  if (SpinP_switch==3){

    for (Mc_AN=1; Mc_AN<=Matomnum; Mc_AN++){
      Gc_AN = M2G[Mc_AN];    
      Cwan = WhatSpecies[Gc_AN];
      for (h_AN=0; h_AN<=FNAN[Gc_AN]; h_AN++){
	Gh_AN = natn[Gc_AN][h_AN];
	Hwan = WhatSpecies[Gh_AN];
	for (i=0; i<Spe_Total_NO[Cwan]; i++){
	  for (j=0; j<Spe_Total_NO[Hwan]; j++){

	    d0 = HisH1[0][0][Mc_AN][h_AN][i][j] - H[0][Mc_AN][h_AN][i][j];  
	    d1 = HisH1[0][1][Mc_AN][h_AN][i][j] - H[1][Mc_AN][h_AN][i][j];  
	    d2 = HisH1[0][2][Mc_AN][h_AN][i][j] - H[2][Mc_AN][h_AN][i][j];  
	    d3 = HisH1[0][3][Mc_AN][h_AN][i][j] - H[3][Mc_AN][h_AN][i][j];  
            My_Norm += d0*d0 + d1*d1 + d2*d2 + d3*d3;

            d0 = HisH2[0][0][Mc_AN][h_AN][i][j] - iHNL[0][Mc_AN][h_AN][i][j];
            d1 = HisH2[0][1][Mc_AN][h_AN][i][j] - iHNL[1][Mc_AN][h_AN][i][j];
            d2 = HisH2[0][2][Mc_AN][h_AN][i][j] - iHNL[2][Mc_AN][h_AN][i][j];
            My_Norm += d0*d0 + d1*d1 + d2*d2;

	  }
	}
      }
    }

  }

  else{

    for (spin=0; spin<=SpinP_switch; spin++){
      for (Mc_AN=1; Mc_AN<=Matomnum; Mc_AN++){
	Gc_AN = M2G[Mc_AN];    
	Cwan = WhatSpecies[Gc_AN];
	for (h_AN=0; h_AN<=FNAN[Gc_AN]; h_AN++){
	  Gh_AN = natn[Gc_AN][h_AN];
	  Hwan = WhatSpecies[Gh_AN];
	  for (i=0; i<Spe_Total_NO[Cwan]; i++){
	    for (j=0; j<Spe_Total_NO[Hwan]; j++){
  	      d = HisH1[0][spin][Mc_AN][h_AN][i][j] - H[spin][Mc_AN][h_AN][i][j];  
              My_Norm += d*d;
	    }
	  }
	}
      }
    }
  }

  /****************************************************
    MPI: 

    My_Norm
  ****************************************************/

  MPI_Allreduce(&My_Norm, &Norm, 1, MPI_DOUBLE, MPI_SUM, mpi_comm_level1);

  /****************************************************
    find an optimum mixing weight
  ****************************************************/

  Store_Mixing_History(Norm/(double)atomnum);

  if (SCF_iter>1) Update_Mixing_Weight(limit, MIX_RESIDUAL);

  update_history(dim, MIX_HAMILTONIAN, SCF_iter==1 ? 1.0 : Mixing_weight);

  /* In case of RMM-DIIS */

  if (Mixing_switch==1 || Mixing_switch==6){

    for (spin=0; spin<=SpinP_switch; spin++){

      for (Mc_AN=1; Mc_AN<=Matomnum; Mc_AN++){
	Gc_AN = M2G[Mc_AN];
	ian = Spe_Total_CNO[WhatSpecies[Gc_AN]];
	for (h_AN=0; h_AN<=FNAN[Gc_AN]; h_AN++){
	  Gh_AN = natn[Gc_AN][h_AN];      
	  jan = Spe_Total_CNO[WhatSpecies[Gh_AN]];

	  for (m=0; m<ian; m++){
	    for (n=0; n<jan; n++){
  
              ResidualDM[2][spin][Mc_AN][h_AN][m][n] = DM[0][spin][Mc_AN][h_AN][m][n]
                                                      -DM[1][spin][Mc_AN][h_AN][m][n];

	      DM[2][spin][Mc_AN][h_AN][m][n] = DM[1][spin][Mc_AN][h_AN][m][n];
	      DM[1][spin][Mc_AN][h_AN][m][n] = DM[0][spin][Mc_AN][h_AN][m][n];
	    }
	  }

	  if ( (SpinP_switch==3 && ( SO_switch==1 || Hub_U_switch==1 || 1<=Constraint_NCS_switch
             || Zeeman_NCS_switch==1 || Zeeman_NCO_switch==1 )) && spin<=1 ){ 

	    for (m=0; m<ian; m++){
	      for (n=0; n<jan; n++){

	        iResidualDM[2][spin][Mc_AN][h_AN][m][n] = iDM[0][spin][Mc_AN][h_AN][m][n]
                                                         -iDM[1][spin][Mc_AN][h_AN][m][n];

		iDM[2][spin][Mc_AN][h_AN][m][n] = iDM[1][spin][Mc_AN][h_AN][m][n];
		iDM[1][spin][Mc_AN][h_AN][m][n] = iDM[0][spin][Mc_AN][h_AN][m][n];
	      }
	    }
	  }

	}
      }

    } /* spin */

  } /* if (Mixing_switch==1 || Mixing_switch==6) */

}
