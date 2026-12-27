/**********************************************************************
  Stress_test.c:

     Stress_test.c is a subroutine to check consistency between 
     analytic and numerical stress tensor.

  Log of Stress_test.c:

     15/July/2015  Released by T.Ozaki

***********************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "openmx_common.h"
#include "openmx_run.h"

void Check_Stress(char *argv[])
{
  int i,j,k,pq,Gc_AN;
  int time1,time2,MD_iter;
  double step,sum;
  double smat[4][4];
  double original_tv[4][4];
  double Analytic_Stress[9];
  double Numerical_Stress[9];
  double Utot1,Utot2,Utot3;
  static int numprocs,myid;

  /* MPI */ 

  MPI_Comm_size(mpi_comm_level1,&numprocs);
  MPI_Comm_rank(mpi_comm_level1,&myid);

  /* initialize */

  for (i=0; i<9; i++){
    Analytic_Stress[i]  = 0.0;
    Numerical_Stress[i] = 0.0;
  }

  /* step for calculation of the numerical derivatives */

  step = 0.0001;

  /* flags */

  OpenMX_SetForceTerms(stress_flag);

  /***************************************************************
    calculation of analytic stress tensor without any distortion 
  ****************************************************************/

  MD_iter = 1;
  time1 = truncation(MD_iter,1);
  time2 = DFT(MD_iter,0);

  for (i=0; i<9; i++){
    Analytic_Stress[i] = Stress_Tensor[i];
  }

  /* store original coordinates */

  for (i=1; i<=3; i++){
    for (j=1; j<=3; j++){
      original_tv[i][j] = tv[i][j];
    }
  }

  /***************************************************************
    calculation of numerical stress tensor by finite difference
  ****************************************************************/

  /* loop for pq */

  for (pq=0; pq<9; pq++){

    /**********************
       In  case of -step
    **********************/

    /*  do not use the restart files for later calculations */
    Scf_RestartFromFile = 0;

    /* set scaled tv */ 

    for (i=1; i<=3; i++){
      for (j=1; j<=3; j++){
        smat[i][j] = 0.0;
      }
      smat[i][i] = 1.0;
    }    

    if      (pq==0) smat[1][1] -= step;
    else if (pq==1) smat[1][2] -= step;
    else if (pq==2) smat[1][3] -= step;
    else if (pq==3) smat[2][1] -= step;
    else if (pq==4) smat[2][2] -= step;
    else if (pq==5) smat[2][3] -= step;
    else if (pq==6) smat[3][1] -= step;
    else if (pq==7) smat[3][2] -= step;
    else if (pq==8) smat[3][3] -= step;

    for (i=1; i<=3; i++){
      for (j=1; j<=3; j++){
        sum = 0.0;
        for (k=1; k<=3; k++){
          sum += smat[i][k]*original_tv[j][k];
	}
        tv[j][i] = sum; 
      }
    }

    for (Gc_AN=1; Gc_AN<=atomnum; Gc_AN++){

      Gxyz[Gc_AN][1] =  Cell_Gxyz[Gc_AN][1]*tv[1][1]
                      + Cell_Gxyz[Gc_AN][2]*tv[2][1]
                      + Cell_Gxyz[Gc_AN][3]*tv[3][1] + Grid_Origin[1];

      Gxyz[Gc_AN][2] =  Cell_Gxyz[Gc_AN][1]*tv[1][2]
                      + Cell_Gxyz[Gc_AN][2]*tv[2][2]
                      + Cell_Gxyz[Gc_AN][3]*tv[3][2] + Grid_Origin[2];

      Gxyz[Gc_AN][3] =  Cell_Gxyz[Gc_AN][1]*tv[1][3]
                      + Cell_Gxyz[Gc_AN][2]*tv[2][3]
                      + Cell_Gxyz[Gc_AN][3]*tv[3][3] + Grid_Origin[3];
    }

    /* perform the total energy calculation */

    MD_iter = 2;
    time1 = truncation(MD_iter,1);
    time2 = DFT(MD_iter,0);
    Utot2 = Utot;

    /**********************
       In  case of +step
    **********************/

    /*  do not use the restart files for later calculations */
    Scf_RestartFromFile = 0;

    /* set scaled tv */ 

    for (i=1; i<=3; i++){
      for (j=1; j<=3; j++){
        smat[i][j] = 0.0;
      }
      smat[i][i] = 1.0;
    }    

    if      (pq==0) smat[1][1] += step;
    else if (pq==1) smat[1][2] += step;
    else if (pq==2) smat[1][3] += step;
    else if (pq==3) smat[2][1] += step;
    else if (pq==4) smat[2][2] += step;
    else if (pq==5) smat[2][3] += step;
    else if (pq==6) smat[3][1] += step;
    else if (pq==7) smat[3][2] += step;
    else if (pq==8) smat[3][3] += step;

    for (i=1; i<=3; i++){
      for (j=1; j<=3; j++){
        sum = 0.0;
        for (k=1; k<=3; k++){
          sum += smat[i][k]*original_tv[j][k];
	}
        tv[j][i] = sum; 
      }
    }

    for (Gc_AN=1; Gc_AN<=atomnum; Gc_AN++){

      Gxyz[Gc_AN][1] =  Cell_Gxyz[Gc_AN][1]*tv[1][1]
                      + Cell_Gxyz[Gc_AN][2]*tv[2][1]
                      + Cell_Gxyz[Gc_AN][3]*tv[3][1] + Grid_Origin[1];

      Gxyz[Gc_AN][2] =  Cell_Gxyz[Gc_AN][1]*tv[1][2]
                      + Cell_Gxyz[Gc_AN][2]*tv[2][2]
                      + Cell_Gxyz[Gc_AN][3]*tv[3][2] + Grid_Origin[2];

      Gxyz[Gc_AN][3] =  Cell_Gxyz[Gc_AN][1]*tv[1][3]
                      + Cell_Gxyz[Gc_AN][2]*tv[2][3]
                      + Cell_Gxyz[Gc_AN][3]*tv[3][3] + Grid_Origin[3];
    }

    /* perform total energy calculation */

    MD_iter = 3;
    time1 = truncation(MD_iter,1);
    time2 = DFT(MD_iter,0);
    Utot3 = Utot;

    /**********************
       numerical stress
    **********************/

    Numerical_Stress[pq] = 0.5*(Utot3 - Utot2)/step;     
  }

  OpenMX_WriteConsistency(1, argv[1], step, Analytic_Stress, Numerical_Stress);
}
