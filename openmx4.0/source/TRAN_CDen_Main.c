#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <mpi.h>
#include <unistd.h>
#include "openmx_common.h"
#include "cube_text.h"
#include "fft_grid.h"
#include "fft_lines.h"
#include "lapack_prototypes.h"
#include "tran_prototypes.h"
#include "tran_variables.h"
#include "tran_poisson_line.h"




static void TRAN_Calc_Orb2Real(int NUM_c, int *MP, double **JOrb, double *JReal, dcomplex *SCC)
{
  int myid;
  int Mc_AN, Gc_AN;
  int h_AN, Gh_AN, Mh_AN, Rnh;
  int Nog, Nc, Nh;
  int i, j, GN, Rn;

  MPI_Comm_rank(mpi_comm_level1, &myid);

  for (Mc_AN = 1; Mc_AN <= Matomnum; Mc_AN++){

    Gc_AN = M2G[Mc_AN];

    for (h_AN = 0; h_AN <= FNAN[Gc_AN]; h_AN++){

      Gh_AN = natn[Gc_AN][h_AN];
      Mh_AN = F_G2M[Gh_AN];
      Rnh = ncn[Gc_AN][h_AN];

      if (atv_ijk[Rnh][1] != 0) continue;

      for (Nog = 0; Nog < NumOLG[Mc_AN][h_AN]; Nog++){

        Nc = GListTAtoms1[Mc_AN][h_AN][Nog];
        Nh = GListTAtoms2[Mc_AN][h_AN][Nog];
        GN = GridListAtom[Mc_AN][Nc];

        Rn = CellListAtom[Mc_AN][Nc];

        if (G2ID[Gh_AN] == myid){
          for (i = 0; i < Spe_Total_CNO[WhatSpecies[Gc_AN]]; i++){
            for (j = 0; j < Spe_Total_CNO[WhatSpecies[Gh_AN]]; j++){

              JReal[GN] += JOrb[MP[Gc_AN] + i - 1][MP[Gh_AN] + j - 1]
                * Orbs_Grid[Mc_AN][Nc][i] * Orbs_Grid[Mh_AN][Nh][j];/* AITUNE */

              /*if (atv_ijk[Rn][1] == 0) JReal[GN] += SumJ0;*/

            }/*for (j = 0; j < NO1; j++)*/
          }/*for (i = 0; i < NO0; i++)*/
        }/*if (G2ID[Gh_AN] == myid)*/
        else{
          for (i = 0; i < Spe_Total_CNO[WhatSpecies[Gc_AN]]; i++){
            for (j = 0; j < Spe_Total_CNO[WhatSpecies[Gh_AN]]; j++){

              JReal[GN] += JOrb[MP[Gc_AN] + i - 1][MP[Gh_AN] + j - 1]
                * Orbs_Grid[Mc_AN][Nc][i] * Orbs_Grid_FNAN[Mc_AN][h_AN][Nog][j];/* AITUNE */

              /*if (atv_ijk[Rn][1] == 0) JReal[GN] += SumJ0;*/

            } /*for (j = 0; j < NO1; j++)*/
          } /*for (i = 0; i < NO0; i++)*/
        } /*if (G2ID[Gh_AN] != myid)*/

      } /*for (Nog = 0; Nog < NumOLG[Mc_AN][h_AN]; Nog++)*/
    } /*for (h_AN = 0; h_AN <= FNAN[Gc_AN]; h_AN++)*/
  } /*for (Mc_AN = 1; Mc_AN <= Matomnum; Mc_AN++)*/
 
  MPI_Allreduce(MPI_IN_PLACE, JReal, TNumGrid, MPI_DOUBLE, MPI_SUM, mpi_comm_level1);

} /*static void TRAN_Calc_Orb2Real*/





static void TRAN_Current_dOrb(int NUM_c, int *MP, double ***JSym, double **JASym, double **JReal)
{
  int myid;
  int Mc_AN, Gc_AN;
  int h_AN, Gh_AN, Mh_AN, Rnh;
  int Nog, Nc, Nh;
  int i, j, GN, Rn;
  int iaxis;
  double x, y, z, Cxyz[4];
  double **dorbs0, tmp[3];

  dorbs0 = (double**)malloc(sizeof(double*) * 4);
  for (iaxis = 0; iaxis < 4; iaxis++)
    dorbs0[iaxis] = (double*)malloc(sizeof(double)*List_YOUSO[7]);
  /*
  Resiprocal fractiona coordinate -> Cartecian
  */
  for (i = 0; i < NUM_c; i++){
    for (j = 0; j < NUM_c; j++){
      for (iaxis = 0; iaxis < 2; iaxis++) tmp[iaxis] = JSym[iaxis][i][j];
      for (iaxis = 0; iaxis < 3; iaxis++)
        JSym[iaxis][i][j] = rtv[2][iaxis + 1] * tmp[0]
                          + rtv[3][iaxis + 1] * tmp[1];
    } /* for (i = 0; i < NUM_c; i++)*/
  } /* for (j = 0; j < NUM_c; j++)*/

  MPI_Comm_rank(mpi_comm_level1, &myid);

  for (Mc_AN = 1; Mc_AN <= Matomnum; Mc_AN++){

    Gc_AN = M2G[Mc_AN];

    for (h_AN = 0; h_AN <= FNAN[Gc_AN]; h_AN++){

      Gh_AN = natn[Gc_AN][h_AN];
      Mh_AN = F_G2M[Gh_AN];
      Rnh = ncn[Gc_AN][h_AN];

      if (atv_ijk[Rnh][1] != 0) continue;

      for (Nog = 0; Nog < NumOLG[Mc_AN][h_AN]; Nog++){

        Nc = GListTAtoms1[Mc_AN][h_AN][Nog];
        Nh = GListTAtoms2[Mc_AN][h_AN][Nog];
        GN = GridListAtom[Mc_AN][Nc];

        Rn = CellListAtom[Mc_AN][Nc];
        if (atv_ijk[Rn][1] != 0) continue;

        Get_Grid_XYZ(GN, Cxyz);
       /*
        Get derivatve at GN1, species Cwan1
        */
        x = Cxyz[1] + atv[Rn][1] - Gxyz[Gc_AN][1];
        y = Cxyz[2] + atv[Rn][2] - Gxyz[Gc_AN][2];
        z = Cxyz[3] + atv[Rn][3] - Gxyz[Gc_AN][3];

        Get_dOrbitals(WhatSpecies[Gc_AN], x, y, z, dorbs0);

        if (G2ID[Gh_AN] == myid){
          for (iaxis = 0; iaxis < 3; iaxis++){
            for (i = 0; i < Spe_Total_CNO[WhatSpecies[Gc_AN]]; i++){
              for (j = 0; j < Spe_Total_CNO[WhatSpecies[Gh_AN]]; j++){
                 JReal[iaxis][GN] +=
                  + JASym[MP[Gc_AN] + i - 1][MP[Gh_AN] + j - 1]
                  * dorbs0[iaxis + 1][i] * Orbs_Grid[Mh_AN][Nh][j]
                  + JSym[iaxis][MP[Gc_AN] + i - 1][MP[Gh_AN] + j - 1]
                  * Orbs_Grid[Mc_AN][Nc][i] * Orbs_Grid[Mh_AN][Nh][j];/* AITUNE */
              }/*for (j = 0; j < NO1; j++)*/
            }/*for (i = 0; i < NO0; i++)*/
          }/*(iaxis = 0; iaxis < 3; iaxis++)*/
        }/*if (G2ID[Gh_AN] == myid)*/
        else{
          for (iaxis = 0; iaxis < 3; iaxis++){
            for (i = 0; i < Spe_Total_CNO[WhatSpecies[Gc_AN]]; i++){
              for (j = 0; j < Spe_Total_CNO[WhatSpecies[Gh_AN]]; j++){
                JReal[iaxis][GN] +=
                  + JASym[MP[Gc_AN] + i - 1][MP[Gh_AN] + j - 1]
                  * dorbs0[iaxis + 1][i] * Orbs_Grid_FNAN[Mc_AN][h_AN][Nog][j]
                  + JSym[iaxis][MP[Gc_AN] + i - 1][MP[Gh_AN] + j - 1]
                  * Orbs_Grid[Mc_AN][Nc][i] * Orbs_Grid_FNAN[Mc_AN][h_AN][Nog][j];/* AITUNE */
              } /*for (j = 0; j < NO1; j++)*/
            } /*for (i = 0; i < NO0; i++)*/
          }/*(iaxis = 0; iaxis < 3; iaxis++)*/
        } /*if (G2ID[Gh_AN] != myid)*/

      } /*for (Nog = 0; Nog < NumOLG[Mc_AN][h_AN]; Nog++)*/
    } /*for (h_AN = 0; h_AN <= FNAN[Gc_AN]; h_AN++)*/
  } /*for (Mc_AN = 1; Mc_AN <= Matomnum; Mc_AN++)*/
  /*
  Cartecian -> Fractional coordinate
  */
  for (GN = 0; GN < TNumGrid; GN++){
    for (iaxis = 0; iaxis < 3; iaxis++) tmp[iaxis] = JReal[iaxis][GN];
    for (iaxis = 0; iaxis < 3; iaxis++)
      JReal[iaxis][GN] = (tv[iaxis + 1][1] * tmp[0]
                        + tv[iaxis + 1][2] * tmp[1]
                        + tv[iaxis + 1][3] * tmp[2]);
  } /*for (i1 = 0; i1 < TNumGrid; i1++)*/

  for (iaxis = 0; iaxis < 3; iaxis++)
    MPI_Allreduce(MPI_IN_PLACE, JReal[iaxis], TNumGrid, MPI_DOUBLE, MPI_SUM, mpi_comm_level1);

  for (iaxis = 0; iaxis < 4; iaxis++) free(dorbs0[iaxis]);
  free(dorbs0);
} /*static void TRAN_Current_dOrb*/



static void TRAN_Integrate1D(double **Jmat, dcomplex **Jbound, double *Current)
{
  int i1, i2, i3, iside, myid;
  double Jloc, Jtot, length_tv1;

  MPI_Comm_rank(mpi_comm_level1, &myid);

  length_tv1 = length_gtv[1] * Ngrid1;

  if (myid == Host_ID) printf("    Sum of current in real space [Ampere] \n");

  for (iside = 0; iside < 2; iside++){
    Jtot = 0.0;
    for (i1 = 0; i1 < Ngrid1; i1++){
      for (i2 = 0; i2 < Ngrid2; i2++){
        for (i3 = 0; i3 < Ngrid3; i3++){
          Jbound[iside][i3 + i2*Ngrid3].r = Jbound[iside][i3 + i2*Ngrid3].r
            + Jmat[iside][i3 + i2*Ngrid3 + i1*Ngrid3*Ngrid2] * length_gtv[1];
 
          Jtot += Jmat[iside][i3 + i2*Ngrid3 + i1*Ngrid3*Ngrid2];
        } /*for (i3 = 0; i3 < Ngrid3; i3++)*/
      } /*for (i2 = 0; i2 < Ngrid2; i2++)*/
    } /*for (i1 = 0; i1 < Ngrid1; i1++)*/

    Jtot *= 0.0066236178 * GridVol;
    if (myid == Host_ID) {
      if(iside == 0) printf("      Left: %15.5e\n", Jtot);
      else printf("      Right: %15.5e\n", Jtot);
    }

  } /*for (iside = 0; iside < 2; iside++)*/
  
  for (iside = 0; iside < 2; iside++){
    for (i2 = 0; i2 < Ngrid2; i2++){
      for (i3 = 0; i3 < Ngrid3; i3++){

        /*Fractional -> Cartesian*/
        Jloc = Current[i3 + i2*Ngrid3 + iside*(Ngrid1 - 1)*Ngrid3*Ngrid2] / length_tv1;

        /*Cartesian -> Fractional*/
        Current[i3 + i2*Ngrid3 + iside*(Ngrid1 - 1)*Ngrid3*Ngrid2] = 
          Jbound[iside][i3 + i2*Ngrid3].r * length_tv1;

        /*Cartesian*/
        Jbound[iside][i3 + i2*Ngrid3].r = Jbound[iside][i3 + i2*Ngrid3].r - Jloc;
        Jbound[iside][i3 + i2*Ngrid3].i = 0.0;
      } /*for (i3 = 0; i3 < Ngrid3; i3++)*/
    } /*for (i2 = 0; i2 < Ngrid2; i2++)*/
  } /*for (iside = 0; iside < 2; iside++)*/
} /* static void TRAN_Integrate1D */





static void TRAN_Current_NonLoc(double *Rho, double **Current)
{
  int iaxis, jaxis;
  int i1, i2, i3;
  int i1p, i2p, i3p;
  int i1m, i2m, i3m;
  double dfrac1, dfrac2, dfrac3, dcurrent[3][3], tmp[3];

  dfrac1 = 2.0 / (double)Ngrid1;
  dfrac2 = 2.0 / (double)Ngrid2;
  dfrac3 = 2.0 / (double)Ngrid3;

  /*Fractional coordinate*/

  for (i1 = 0; i1 < Ngrid1; i1++) {

    if (i1 == 0) i1m = i1;
    else i1m = (i1 - 1 + Ngrid1) % Ngrid1;

    if (i1 == Ngrid1 - 1) i1p = i1;
    else i1p = (i1 + 1 + Ngrid1) % Ngrid1;

    for (i2 = 0; i2 < Ngrid2; i2++) {
      i2m = (i2 - 1 + Ngrid2) % Ngrid2;
      i2p = (i2 + 1 + Ngrid2) % Ngrid2;
      for (i3 = 0; i3 < Ngrid3; i3++) {
        i3m = (i3 - 1 + Ngrid3) % Ngrid3;
        i3p = (i3 + 1 + Ngrid3) % Ngrid3;

        for (iaxis = 0; iaxis < 3; iaxis++) {

          if (i1 == 0 || i1 == Ngrid1 - 1) {
            dcurrent[iaxis][0] =
              (Current[iaxis][i3 + i2*Ngrid3 + i1p*Ngrid2*Ngrid3]
                - Current[iaxis][i3 + i2*Ngrid3 + i1m*Ngrid2*Ngrid3]) / (0.5 * dfrac1);
          }
          else {
            dcurrent[iaxis][0] =
              (Current[iaxis][i3 + i2*Ngrid3 + i1p*Ngrid2*Ngrid3]
                - Current[iaxis][i3 + i2*Ngrid3 + i1m*Ngrid2*Ngrid3]) / dfrac1;
          } /*if (i1 != 0 && i1 != Ngrid1 - 1)*/

          dcurrent[iaxis][1] =
            (Current[iaxis][i3 + i2p*Ngrid3 + i1*Ngrid2*Ngrid3]
              - Current[iaxis][i3 + i2m*Ngrid3 + i1*Ngrid2*Ngrid3]) / dfrac2;

          dcurrent[iaxis][2] =
            (Current[iaxis][i3p + i2*Ngrid3 + i1*Ngrid2*Ngrid3]
              - Current[iaxis][i3m + i2*Ngrid3 + i1*Ngrid2*Ngrid3]) / dfrac3;
        }
        /*
        Fractional coord. -> Cartecian
        */
        for (iaxis = 0; iaxis < 3; iaxis++) {
          for (jaxis = 0; jaxis < 3; jaxis++) tmp[jaxis] = dcurrent[iaxis][jaxis];
          for (jaxis = 0; jaxis < 3; jaxis++) {
            dcurrent[iaxis][jaxis] = (rtv[1][jaxis + 1] * tmp[0]
                                    + rtv[2][jaxis + 1] * tmp[1]
                                    + rtv[3][jaxis + 1] * tmp[2]) / (2.0 * PI);
          } /*for (jaxis = 0; jaxis < 3; jaxis++)*/
        }/*for (iaxis = 0; iaxis < 3; iaxis++)*/
   
        for (iaxis = 0; iaxis < 3; iaxis++) {
          for (jaxis = 0; jaxis < 3; jaxis++) tmp[jaxis] = dcurrent[jaxis][iaxis];
          for (jaxis = 0; jaxis < 3; jaxis++) {
            dcurrent[jaxis][iaxis] = (rtv[1][jaxis + 1] * tmp[0]
                                    + rtv[2][jaxis + 1] * tmp[1]
                                    + rtv[3][jaxis + 1] * tmp[2]) / (2.0 * PI);
          } /*for (jaxis = 0; jaxis < 3; jaxis++)*/
        }/*for (iaxis = 0; iaxis < 3; iaxis++)*/

        Rho[i3 + i2*Ngrid3 + i1*Ngrid2*Ngrid3] =
          -(dcurrent[0][0] + dcurrent[1][1] + dcurrent[2][2]);

      } /*for (i3 = 0; i3 < Ngrid3; i3++)*/
    } /*for (i2 = 0; i2 < Ngrid2; i2++)*/
  } /*for (i1 = 1; i1 < Ngrid1; i1++)*/

} /*static void TRAN_Current_NonLoc*/

static void TRAN_Current_Boundary(dcomplex **JBound)
{
  dcomplex *rows[Ngrid2];
  for (int side=0; side<2; side++){
    for (int j=0; j<Ngrid2; j++) rows[j] = JBound[side]+(size_t)j*Ngrid3;
    Grid_FFT_Plane(rows,Ngrid2,Ngrid3);
  }
}

static void FFT2D_CurrentDensity(double *ReRhok, double *ImRhok)
{
  int BN_AB, BN_CB;
  double tmp0;
  double *ReRhor, *ImRhor;

  ReRhor = (double*)malloc(sizeof(double)*My_Max_NumGridB);
  ImRhor = (double*)malloc(sizeof(double)*My_Max_NumGridB);

  /* set ReRhor and ImRhor */

  for (BN_AB = 0; BN_AB < My_NumGridB_AB; BN_AB++){
    ReRhor[BN_AB] = ReRhok[BN_AB];
    ImRhor[BN_AB] = 0.0;
  } /* for (BN_AB = 0; BN_AB < My_NumGridB_AB; BN_AB++) */

  /****************************************************
  FFT of Dens
  ****************************************************/

  FFT2D_Poisson(ReRhor, ImRhor, ReRhok, ImRhok);

  tmp0 = 1.0 / (double)(Ngrid3*Ngrid2);
  for (BN_CB = 0; BN_CB<My_NumGridB_CB; BN_CB++){
    ReRhok[BN_CB] *= tmp0;
    ImRhok[BN_CB] *= tmp0;
  } /* for (BN_CB = 0; BN_CB<My_NumGridB_CB; BN_CB++) */

  /* freeing of arrays */

  free(ReRhor);
  free(ImRhor);
} /*static void FFT2D_CurrentDensity*/

static void TRAN_Poisson_Current(double *Rho, dcomplex **Jbound)
{
  int i, k1, k2, k3;
  int GN, GNs, BN_CB, N2D_12, N2D_23;
  double Gx, Gy, Gz;
  double da2, Gpara2;
  int myid, numprocs;
  dcomplex *DL, *D, *DU, *B;
  INTEGER n, nrhs, ldb, info;
  double *ReRhok, *ImRhok;

  MPI_Comm_size(mpi_comm_level1, &numprocs);
  MPI_Comm_rank(mpi_comm_level1, &myid);

  MPI_Barrier(mpi_comm_level1);

  /****************************************************
  allocation of arrays
  ****************************************************/

  DL = (dcomplex*)malloc(sizeof(dcomplex)*Ngrid1);
  D = (dcomplex*)malloc(sizeof(dcomplex)*Ngrid1);
  DU = (dcomplex*)malloc(sizeof(dcomplex)*Ngrid1);
  B = (dcomplex*)malloc(sizeof(dcomplex)*Ngrid1);

  ReRhok = (double*)malloc(sizeof(double)*My_Max_NumGridB);
  ImRhok = (double*)malloc(sizeof(double)*My_Max_NumGridB);
  N2D_12 = Ngrid1*Ngrid2;
  for (i = 0; i < My_Max_NumGridB; i++){
    ReRhok[i] = 0.0;
    ImRhok[i] = 0.0;
  }
  for (i = 0; i < My_NumGridB_AB; i++){
    ReRhok[i] = Rho[i + ((myid*N2D_12 + numprocs - 1) / numprocs)*Ngrid3];
  }
  for (i = 0; i < TNumGrid; i++) Rho[i] = 0.0;

  /****************************************************
  FFT of charge density on the b-c plane
  ****************************************************/

  FFT2D_CurrentDensity(ReRhok, ImRhok);

  /****************************************************
  solve finite difference equations
  ****************************************************/

  if (Ngrid1<2){
    fprintf(stderr, "The current density boundary conditions require at least two grid points.\n");
    MPI_Abort(mpi_comm_level1, EXIT_FAILURE);
    exit(EXIT_FAILURE);
  }
  const TRAN_LineGrid grid = TRAN_Line_Grid(myid, numprocs);
  da2 = grid.step2;

  for (BN_CB = 0; BN_CB<My_NumGridB_CB; BN_CB += Ngrid1){

    TRAN_Prepare_Line(grid.first+BN_CB, &k2, &k3, da2, -da2,
                      ReRhok+BN_CB, ImRhok+BN_CB, DL, D, DU, B);

    /* add the boundary condition */
    B[0].r = B[0].r - 2.0 * sqrt(da2) * Jbound[0][k3 + k2*Ngrid3].r;
    B[0].i = B[0].i - 2.0 * sqrt(da2) * Jbound[0][k3 + k2*Ngrid3].i;
    B[Ngrid1 - 1].r = B[Ngrid1 - 1].r + 2.0 * sqrt(da2) * Jbound[1][k3 + k2*Ngrid3].r;
    B[Ngrid1 - 1].i = B[Ngrid1 - 1].i + 2.0 * sqrt(da2) * Jbound[1][k3 + k2*Ngrid3].i;
    DL[Ngrid1 - 2].r = 2.0;
    DU[0].r = 2.0;

    /* solve the linear equation */

    if (k2 == 0 && k3 == 0) {
      ReRhok[BN_CB] = 0.0;
      ReRhok[BN_CB + 1] = (B[0].r - D[0].r * ReRhok[BN_CB]) / DU[0].r;
      for (k1 = 1; k1 < Ngrid1 - 1; k1++) {
        ReRhok[BN_CB + k1 + 1] = (B[k1].r
          - DL[k1 - 1].r * ReRhok[BN_CB + k1 - 1]
           - D[k1    ].r * ReRhok[BN_CB + k1    ]) / DU[k1].r;
      }
      for (k1 = 0; k1 < Ngrid1; k1++) {
        ImRhok[BN_CB + k1] = 0;
      }
      /*printf("DEBUG5:  %15.5e  %15.5e\n", DL[Ngrid1 - 2].r * ReRhok[Ngrid1 - 2] + D[Ngrid1 - 1].r * ReRhok[Ngrid1 - 1], B[Ngrid1 - 1].r);*/
    }
    else {
      TRAN_Solve_Line(DL, D, DU, B, ReRhok+BN_CB, ImRhok+BN_CB);
    }

  } /* BN2 */

  /****************************************************
  find the Hartree potential in real space
  ****************************************************/

  Get_Value_inReal2D(0, &Rho[((myid*N2D_12 + numprocs - 1) / numprocs)*Ngrid3], 
    NULL, ReRhok, ImRhok);
  MPI_Allreduce(MPI_IN_PLACE, Rho, TNumGrid, MPI_DOUBLE, MPI_SUM, mpi_comm_level1);

  /****************************************************
  freeing of arrays
  ****************************************************/

  free(DL);
  free(D);
  free(DU);
  free(B);
  free(ReRhok);
  free(ImRhok);
}

static void TRAN_Current_AddNLoc(double *Rho, double **Current)
{
  int i1, i2, i3;
  int i1p, i2p, i3p;
  int i1m, i2m, i3m;
  double dfrac1, dfrac2, dfrac3;
  int myid;

  MPI_Comm_rank(mpi_comm_level1, &myid);

  for (i1 = 0; i1 < Ngrid1; i1++) {/*DEBUG*/
    dfrac1 = 0.0;/*DEBUG*/
    for (i2 = 0; i2 < Ngrid2*Ngrid3; i2++)/*DEBUG*/
      dfrac1 += Current[0][i2 + i1*Ngrid2*Ngrid3] / (length_gtv[1] * Ngrid1);/*DEBUG*/
    dfrac1 *= 0.0066236178 * GridVol / length_gtv[1];/*DEBUG*/
    /*if(myid == Host_ID) printf("DEBUG2: %d %15.7e\n", i1, dfrac1);*/
  }/*DEBUG*/
  /*if (myid == Host_ID) printf("DEBUG2: \n");*/

  dfrac1 = 2.0 / (double)Ngrid1;
  dfrac2 = 2.0 / (double)Ngrid2;
  dfrac3 = 2.0 / (double)Ngrid3;

  /*Fractional coordinate*/

  for (i1 = 0; i1 < Ngrid1; i1++){
    i1m = (i1 - 1 + Ngrid1) % Ngrid1;
    i1p = (i1 + 1 + Ngrid1) % Ngrid1;
    for (i2 = 0; i2 < Ngrid2; i2++){
      i2m = (i2 - 1 + Ngrid2) % Ngrid2;
      i2p = (i2 + 1 + Ngrid2) % Ngrid2;
      for (i3 = 0; i3 < Ngrid3; i3++){
        i3m = (i3 - 1 + Ngrid3) % Ngrid3;
        i3p = (i3 + 1 + Ngrid3) % Ngrid3;

        if (i1 != 0 && i1 != Ngrid1 - 1){
          Current[0][i3 + i2*Ngrid3 + i1*Ngrid2*Ngrid3] -=
            ( Rho[i3 + i2*Ngrid3 + i1p*Ngrid2*Ngrid3]
            - Rho[i3 + i2*Ngrid3 + i1m*Ngrid2*Ngrid3]) / dfrac1;
        } /*if (i1 != 0 && i1 != Ngrid1 - 1)*/

        Current[1][i3 + i2*Ngrid3 + i1*Ngrid2*Ngrid3] -=
          ( Rho[i3 + i2p*Ngrid3 + i1*Ngrid2*Ngrid3]
          - Rho[i3 + i2m*Ngrid3 + i1*Ngrid2*Ngrid3]) / dfrac2;

        Current[2][i3 + i2*Ngrid3 + i1*Ngrid2*Ngrid3] -=
          ( Rho[i3p + i2*Ngrid3 + i1*Ngrid2*Ngrid3]
          - Rho[i3m + i2*Ngrid3 + i1*Ngrid2*Ngrid3]) / dfrac3;
      } /*for (i3 = 0; i3 < Ngrid3; i3++)*/
    } /*for (i2 = 0; i2 < Ngrid2; i2++)*/
  } /*for (i1 = 1; i1 < Ngrid1; i1++)*/

  for (i1 = 0; i1 < Ngrid1; i1++) {/*DEBUG*/
    dfrac1 = 0.0;/*DEBUG*/
    for (i2 = 0; i2 < Ngrid2*Ngrid3; i2++)/*DEBUG*/
      dfrac1 += Current[0][i2 + i1*Ngrid2*Ngrid3] / (length_gtv[1] * Ngrid1);/*DEBUG*/
    dfrac1 *= 0.0066236178 * GridVol / length_gtv[1];/*DEBUG*/
    /*if (myid == Host_ID) printf("DEBUG2: %d  %15.7e\n", i1, dfrac1);*/
  }/*DEBUG*/

} /*static void TRAN_Current_AddNLoc*/

static void TRAN_Current_Spin(double ***CDensity){
  int iaxis, i;
  double CDensity0;

  if (SpinP_switch == 0){
    for (iaxis = 0; iaxis < 3; iaxis++){
      for (i = 0; i < TNumGrid; i++) CDensity[0][iaxis][i] = 2.0 * CDensity[0][iaxis][i];
    } /*for (iaxis = 0; iaxis < 3; iaxis++)*/
  } /*if (SpinP_switch == 0)*/
  else{
    for (iaxis = 0; iaxis < 3; iaxis++){
      for (i = 0; i < TNumGrid; i++){
        CDensity0 = CDensity[0][iaxis][i] + CDensity[1][iaxis][i];
        CDensity[1][iaxis][i] = CDensity[0][iaxis][i] - CDensity[1][iaxis][i];
        CDensity[0][iaxis][i] = CDensity0;
      } /*for (i = 0; i < TNumGrid; i++)*/
    } /* for (iaxis = 0; iaxis < 3; iaxis++) */
  } /*if (SpinP_switch != 0)*/
} /*static void TRAN_Current_Spin*/

static void Print_CubeTitle_CDensity(FILE *fp, int ispin)
{
  Print_GridTitle(fp, ispin == 0 ? " Charge Current Density \n" : " Spin Current Density \n");
  Print_GridTitle(fp, " The component parallel to the a-axis \n");
  Print_CubeCell(fp, 1, 1, 1);
} /* static void Print_CubeTitle_CDensity */

/* Open the file of one component of the current and announce it.  Its name
   carries kind and the extension; owner and axis complete the message. */
static FILE *open_current(int ispin, const char *owner, const char *kind, const char *axis,
                          const char *extension, const char *mode)
{
  static const struct { const char *file, *part, *label, *note; } component[4] = {
    {"curden",   "",   "Charge-current density",       ""},
    {"scurden",  "",   "Spin-current density",         ""},
    {"odcurden", "_r", "Off-diagonal current density", " (real)"},
    {"odcurden", "_i", "Off-diagonal current density", " (imaginal)"}
  };
  char path[YOUSO10];
  FILE *fp;

  snprintf(path, sizeof(path), "%s%s.%s%s%s%s", filepath, filename,
           component[ispin].file, kind, component[ispin].part, extension);
  printf("  %s%s%s%s: %s\n", owner, component[ispin].label, axis, component[ispin].note, path);
  if ((fp = fopen(path, mode)) == NULL) printf("Failure of saving CurrentDensity\n");
  return fp;
} /* static FILE *open_current */

static void TRAN_Current_OutPutCube(double ***CDensity, int components)
{
  int ispin, igrid, myid;
  FILE *fp;
  double length_tv1;
  double *CDensity0;

  MPI_Comm_rank(mpi_comm_level1, &myid);
  if (myid != Host_ID) return;

  length_tv1 = length_gtv[1] * Ngrid1;
  CDensity0 = (double*)malloc(sizeof(double)*(TNumGrid));

  for (ispin = 0; ispin < components; ispin++){

    fp = open_current(ispin, "", "1", " along a-axis",
                      OutData_bin_flag ? ".cube.bin" : ".cube", OutData_bin_flag ? "wb" : "w");
    if (fp == NULL) continue;

    for (igrid = 0; igrid < TNumGrid; igrid++)
      CDensity0[igrid] = CDensity[ispin][0][igrid] / length_tv1;

    Print_CubeTitle_CDensity(fp, ispin);
    if (OutData_bin_flag) fwrite(CDensity0, sizeof(double), TNumGrid, fp);
    else cube_print(fp, CDensity0, NULL, CubeCopy, (long)Ngrid1*Ngrid2, Ngrid3, 1);
    fclose(fp);
  } /*for (ispin = 0; ispin < components; ispin++)*/

  free(CDensity0);

} /*static void TRAN_Current_OutPutCube*/

static void Print_VectorData_CDensity(
  double **CDensity, int ispin, int numcur, int *curindx)
{
  FILE *fp;
  int i, myid;
  double Cxyz[4];

  MPI_Comm_rank(mpi_comm_level1, &myid);
  if (myid != Host_ID) return;

  fp = open_current(ispin, "", "", "",
                    OutData_bin_flag ? ".xsf.bin" : ".xsf", OutData_bin_flag ? "wb" : "w");
  if (fp == NULL) return;

  Print_VectorHead(fp, OutData_bin_flag, numcur);
  Print_VectorAtoms(fp);
  for (i = 0; i < numcur; i++){
    const int GN = curindx[i];
    Get_Grid_XYZ(GN, Cxyz);
    Print_VectorPoint(fp, Cxyz + 1, CDensity[0][GN], CDensity[1][GN], CDensity[2][GN]);
  }
  fclose(fp);
} /*static void Print_VectorData_CDensity*/

static void TRAN_Current_OutputVector(double ***CDensity, int components)
{
  int ispin, i, iaxis, numcur, i1, i2, i3, GN, interval;
  int *curindx;
  double tmp[3], avecur, avecur0, maxcur;

  interval = 4;
  curindx = (int*)malloc(sizeof(int)*TNumGrid);

  for (ispin = 0; ispin < components; ispin++){
    /*
    Fractional coord. -> Cartecian
    */
    for (i = 0; i < TNumGrid; i++){
      for (iaxis = 0; iaxis < 3; iaxis++) tmp[iaxis] = CDensity[ispin][iaxis][i];
      for (iaxis = 0; iaxis < 3; iaxis++) {
        CDensity[ispin][iaxis][i] = (rtv[1][iaxis + 1] * tmp[0]
                                   + rtv[2][iaxis + 1] * tmp[1]
                                   + rtv[3][iaxis + 1] * tmp[2]) / (2.0 * PI);
      } /*for (iaxis = 0; iaxis < 3; iaxis++)*/

    } /*for (i = 0; i < TNumGrid; i++)*/

    maxcur = 0.0;
    avecur = 0.0;
    numcur = 0;
    for (i1 = 1; i1 < Ngrid1 - 1; i1 += interval){
      for (i2 = 1; i2 < Ngrid2 - 1; i2 += interval){
        for (i3 = 1; i3 < Ngrid3 - 1; i3 += interval){
          GN = i1*Ngrid2*Ngrid3 + i2*Ngrid3 + i3;
          avecur0 = sqrt(CDensity[ispin][0][GN] * CDensity[ispin][0][GN]
                       + CDensity[ispin][1][GN] * CDensity[ispin][1][GN]
                       + CDensity[ispin][2][GN] * CDensity[ispin][2][GN]);
          avecur += avecur0;
          if (avecur0 > maxcur) maxcur = avecur0;
          numcur++;
        }
      }
    }

    avecur /= (double)(1 * numcur);
    maxcur *= 0.1;
    numcur = 0;
    for (i1 = 1; i1 < Ngrid1 - 1; i1 += interval){
      for (i2 = 1; i2 < Ngrid2 - 1; i2 += interval){
        for (i3 = 1; i3 < Ngrid3 - 1; i3 += interval){
          GN = i1*Ngrid2*Ngrid3 + i2*Ngrid3 + i3;
          avecur0 = sqrt( CDensity[ispin][0][GN] * CDensity[ispin][0][GN]
                        + CDensity[ispin][1][GN] * CDensity[ispin][1][GN]
                        + CDensity[ispin][2][GN] * CDensity[ispin][2][GN]);
          if (avecur0 > maxcur) {
            curindx[numcur] = GN;
            numcur++;
          }
        }
      }
    }

    Print_VectorData_CDensity(CDensity[ispin], ispin, numcur, curindx);
  } /*for (ispin = 0; ispin < components; ispin++)*/

  free(curindx);

} /*static void TRAN_Current_OutputVector*/

static void Print_Voronoi_CDensity(double (*VCurrent)[3], int ispin)
{
  FILE *fp;
  int i, j, k;
  int myid;

  MPI_Comm_rank(mpi_comm_level1, &myid);

  if (myid == Host_ID) {

    if ((fp = open_current(ispin, "Voronoi ", "_atom", "", ".xsf", "w")) != NULL) {

      Print_VectorHead(fp, 0, 0);

      for (k = 1; k <= atomnum; k++) {
        i = WhatSpecies[k];
        j = Spe_WhatAtom[i];
        fprintf(fp, "%s   %8.5f  %8.5f  %8.5f  %13.3e  %13.3e  %13.3e\n",
          Atom_Symbol[j],
          Gxyz[k][1] * BohrR, Gxyz[k][2] * BohrR, Gxyz[k][3] * BohrR, 
          VCurrent[k][0], VCurrent[k][1], VCurrent[k][2]);
      }

      fclose(fp);
    }
  } /*if (myid == Host_ID)*/
} /*static void Print_Voronoi_CDensity*/

static void TRAN_Voronoi_CDEN(double ***CDensity, int components)
{
  int Mc_AN, Gc_AN, Nog, GNc, GRc, ispin, iaxis;
  double Cxyz[4], x, y, z, FuzzyW;

  /* The atoms of each component follow those of the previous one. */
  const int stride = atomnum + 1;
  double (*VCurrent)[3] = calloc((size_t)components*stride, sizeof(*VCurrent));
  double *Voronoi_Vol = calloc(stride, sizeof(double));

  for (Mc_AN = 1; Mc_AN <= Matomnum; Mc_AN++) {

    Gc_AN = M2G[Mc_AN];

    for (Nog = 0; Nog<NumOLG[Mc_AN][0]; Nog++) {

      /* calculate fuzzy weight */

      GNc = GridListAtom[Mc_AN][Nog];
      GRc = CellListAtom[Mc_AN][Nog];

      Get_Grid_XYZ(GNc, Cxyz);
      x = Cxyz[1] + atv[GRc][1];
      y = Cxyz[2] + atv[GRc][2];
      z = Cxyz[3] + atv[GRc][3];
      FuzzyW = Fuzzy_Weight(Gc_AN, Mc_AN, 0, x, y, z);

      for (ispin = 0; ispin < components; ispin++) {
        for (iaxis = 0; iaxis < 3; iaxis++) {
          VCurrent[ispin*stride + Gc_AN][iaxis] += FuzzyW * CDensity[ispin][iaxis][GNc] * GridVol;
        }/*for (iaxis = 0; iaxis < 3; iaxis++)*/
      }/*for (ispin = 0; ispin < components; ispin++)*/

      Voronoi_Vol[Gc_AN] += FuzzyW*GridVol*BohrR*BohrR*BohrR;

    }/*for (Nog = 0; Nog<NumOLG[Mc_AN][0]; Nog++)*/

  } /* Mc_AN */

  MPI_Allreduce(MPI_IN_PLACE, VCurrent, 3*components*stride, MPI_DOUBLE, MPI_SUM, mpi_comm_level1);
  MPI_Allreduce(MPI_IN_PLACE, Voronoi_Vol, stride, MPI_DOUBLE, MPI_SUM, mpi_comm_level1);

  for (ispin = 0; ispin < components; ispin++) {
    for (Gc_AN = 1; Gc_AN < atomnum + 1; Gc_AN++) {
      for (iaxis = 0; iaxis < 3; iaxis++) 
        VCurrent[ispin*stride + Gc_AN][iaxis] /= Voronoi_Vol[Gc_AN];
    }/*for (Gc_AN = 1; Gc_AN < atomnum + 1; Gc_AN++)*/

    Print_Voronoi_CDensity(VCurrent + ispin*stride, ispin);

  }/*for (ispin = 0; ispin < components; ispin++)*/

  free(VCurrent);
  free(Voronoi_Vol);

}/*void TRAN_Voronoi_CDEN*/

void TRAN_Output_AveCdensity(double ***CDensity)
{
  FILE *fp;
  int myid, GN, iaxis;
  char file1[YOUSO10];
  double MaxJ0, MaxJ;

  MPI_Comm_rank(mpi_comm_level1, &myid);

  if (myid == Host_ID) {
    sprintf(file1, "%s%s.paranegf", filepath, filename);

    if ((fp = fopen(file1, "a")) != NULL) {

      fprintf(fp, "\nMaximum currentdensity [a.u.]\n\n");

      MaxJ = 0.0;
      for (GN = 0; GN < TNumGrid; GN++) {
        MaxJ0 = 0.0;
        for (iaxis = 0; iaxis < 3; iaxis++)
          MaxJ0 += CDensity[0][iaxis][GN] * CDensity[0][iaxis][GN];
        MaxJ0 = sqrt(MaxJ0);

        if (MaxJ0 > MaxJ)MaxJ = MaxJ0;
      }/* for (GN = 0; GN < TNumGrid; GN++) */

      fprintf(fp, "  Max.Currentdensity   %20.10e\n", MaxJ);

      fclose(fp);

    }/*if ((fp = fopen(file1, "a")) != NULL)*/
    else {
      printf("Failure of saving MOs\n");
    }

  }/* if (myid == Host_ID) */
}

void TRAN_CDen_Main(
  int NUM_c,
  int *MP,
  double ****JLocSym,
  double ***JLocASym,
  double ***Rho,
  double ****Jmat,
  dcomplex *SCC,
  int TRAN_OffDiagonalCurrent)
{
  int myid;
  double ***CDensity;
  double *RRho;
  double **RJmat;
  int ispin, iaxis, i, iside;
  dcomplex **Jbound;

  MPI_Comm_rank(mpi_comm_level1, &myid);

  if (myid == Host_ID) printf("Start Calculation of the currentdensity\n\n");

  /*
  Allocate and initialize array
  */

  CDensity = (double***)malloc(sizeof(double**)*(SpinP_switch + 1));
  for (ispin = 0; ispin <= SpinP_switch; ispin++){
    CDensity[ispin] = (double**)malloc(sizeof(double*)*3);
    for (iaxis = 0; iaxis < 3; iaxis++){
      CDensity[ispin][iaxis] = (double*)malloc(sizeof(double) * TNumGrid);
      for (i = 0; i < TNumGrid; i++){
        CDensity[ispin][iaxis][i] = 0.0;
      }
    }
  }

  RRho = (double*)malloc(sizeof(double)*(TNumGrid));

  RJmat = (double**)malloc(sizeof(double*)*2);
  Jbound = (dcomplex**)malloc(sizeof(dcomplex*) * 2);
  for (iside = 0; iside < 2; iside++){
    RJmat[iside] = (double*)malloc(sizeof(double)*(TNumGrid));
    Jbound[iside] = (dcomplex*)malloc(sizeof(dcomplex)*(Ngrid2*Ngrid3));
  }
  /*
  */
  for (ispin = 0; ispin <= SpinP_switch; ispin++){
    if (myid == Host_ID) printf("  Spin #%d\n", ispin);

    for (i = 0; i < TNumGrid; i++) RRho[i] = 0.0;

    for (iside = 0; iside < 2; iside++){
      for (i = 0; i < TNumGrid; i++) RJmat[iside][i] = 0.0;
      for (i = 0; i < Ngrid2*Ngrid3; i++) {
        Jbound[iside][i].r = 0.0;
        Jbound[iside][i].i = 0.0;
      }
    }

    TRAN_Calc_Orb2Real(NUM_c, MP, Rho[ispin], RRho, SCC);

    TRAN_Calc_Orb2Real(NUM_c, MP, Jmat[ispin][0], RJmat[0], SCC);
    TRAN_Calc_Orb2Real(NUM_c, MP, Jmat[ispin][1], RJmat[1], SCC);

    TRAN_Current_dOrb(NUM_c, MP, JLocSym[ispin], JLocASym[ispin], CDensity[ispin]);
    TRAN_Current_NonLoc(RRho, CDensity[ispin]);

    TRAN_Integrate1D(RJmat, Jbound, CDensity[ispin][0]);
    TRAN_Current_Boundary(Jbound);
    TRAN_Poisson_Current(RRho, Jbound);
    TRAN_Current_AddNLoc(RRho, CDensity[ispin]);
  }
  /*
  */
  if (myid == Host_ID) printf("\nOutput: Currentdensity [a.u.]\n");
  /* The off-diagonal components follow the charge and spin currents on request. */
  const int components = SpinP_switch == 3 && TRAN_OffDiagonalCurrent != 1 ? 2 : SpinP_switch + 1;
  TRAN_Current_Spin(CDensity);
  TRAN_Current_OutPutCube(CDensity, components);
  TRAN_Current_OutputVector(CDensity, components);
  TRAN_Voronoi_CDEN(CDensity, components);
  TRAN_Output_AveCdensity(CDensity);
  /*
  */
  for (ispin = 0; ispin <= SpinP_switch; ispin++){
    for (iaxis = 0; iaxis < 3; iaxis++){
      free(CDensity[ispin][iaxis]);
    }
    free(CDensity[ispin]);
  }
  free(CDensity);
  free(RRho);
  for (iside = 0; iside < 2; iside++){
    free(RJmat[iside]);
    free(Jbound[iside]);
  }
  free(RJmat);
  free(Jbound);
}
