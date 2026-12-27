/**********************************************************************
  Band_DFT_NonCol.c:

     Band_DFT_NonCol.c is a subroutine to perform band calculations
     based on a non-collinear DFT.

  Log of Band_DFT_NonCol.c:

     16/Feb./2019  Released by T. Ozaki

***********************************************************************/

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include "mpi.h"
#include "openmx_common.h"
#include "band_solver.h"
#include "lapack_prototypes.h"
#include "tran_variables.h"
#include <omp.h>

#define  measure_time  0

static double nc_occupation(double energy, int state, double beta)
{
  double x = (energy-ChemP)*beta;
  if (x<=-60.0) x = -60.0;
  if (x>=60.0) x = 60.0;
  return FermiFunc_NC(x, state);
}

/* Determine occupations only after all k-point spectra are available. */
static double band_occupations(int count, int states, double **eigen, int *weights,
                               double sum_weights, double charge, double *Eele0)
{
  double num = 0.0;
  const double temperatures[] = {1.0/kB/(3000.0/eV2Hartree), Beta};
  for (int stage=0; stage<2; stage++){
    double high = 20.0, low = -20.0;
    for (int iter=0; iter<1000; iter++){
      if (!stage || iter>0) ChemP = 0.5*(high+low);
      num = 0.0;
      for (int k=0; k<count; k++){
        for (int l=1; l<=states; l++){
          num += nc_occupation(eigen[k][l], l, temperatures[stage])*(double)weights[k];
        }
      }
      num /= sum_weights;
      double diff = charge - num - system_charge;
      if (diff>=0.0) low = ChemP;
      else high = ChemP;
      if (fabs(diff)<1.0e-12) break;
    }
  }

  if (Solver==4 && TRAN_ChemP_Band==0) ChemP = 0.5*(ChemP_e[0]+ChemP_e[1]);
  Eele0[0] = Eele0[1] = 0.0;
  for (int k=0; k<count; k++){
    for (int l=1; l<=states; l++){
      Eele0[0] += nc_occupation(eigen[k][l], l, Beta)*eigen[k][l]*(double)weights[k];
    }
  }
  Eele0[0] /= sum_weights;
  Uele = Eele0[0];
  return num;
}

/* Arrays [0,4) hold the Hermitian spin blocks, [4,6) their imaginary
   diagonals and [6,8) the two energy-weighted diagonals. */
static void accumulate_density(int n, const int *offset, int first, int last,
                               double k1, double k2, double k3, const double *energy,
                               dcomplex *vectors, double **out, double *window)
{
  int stride = last-first+1;
  if (stride<=0) return;
  int occupied = stride;
  for (int state=0; state<stride; state++){
    int k = first+state;
    if (window){
      window[state] = band_window(energy[k]);
    }
    else {
      double f = nc_occupation(energy[k], k, Beta);
      double weight = sqrt(f);
      for (int orbital=0; orbital<2*n; orbital++){
        dcomplex *v = vectors+(size_t)orbital*stride+state;
        v->r *= weight;
        v->i *= weight;
      }
      if (f<1.0e-13){
        occupied = state+1;
        break;
      }
    }
  }

  size_t p = 0;
  for (int a=1; a<=atomnum; a++){
    const dcomplex *a_vectors = vectors + (size_t)(offset[a]-1)*stride;
    for (int h=0; h<=FNAN[a]; h++){
      int b = natn[a][h];
      int rows = Spe_Total_CNO[WhatSpecies[a]], cols = Spe_Total_CNO[WhatSpecies[b]];
      int cell = ncn[a][h];
      double angle = 2.0*PI*(k1*atv_ijk[cell][1]+k2*atv_ijk[cell][2]+k3*atv_ijk[cell][3]);
      double co = cos(angle), si = sin(angle);
      for (int i=0; i<rows; i++){
        const dcomplex *left = a_vectors+(size_t)i*stride;
        for (int j=0; j<cols; j++, p++){
          const dcomplex *right = vectors + (size_t)(offset[b]+j-1)*stride;
          double re[5] = {0}, im[5] = {0};
          for (int k=0; k<occupied; k++){
            const size_t down = (size_t)n*stride+k;
            double weight = window ? window[k] : 1.0;
            for (int spin=0; spin<3; spin++){
              dcomplex x = left[spin==1 ? down : (size_t)k];
              dcomplex y = right[spin==0 ? (size_t)k : down];
              double r = x.r*y.r+x.i*y.i, v = x.r*y.i-x.i*y.r;
              re[spin] += weight*r;
              im[spin] += weight*v;
              if (!window && spin<2){
                re[3+spin] += r*energy[first+k];
                im[3+spin] += v*energy[first+k];
              }
            }
          }
          for (int spin=0; spin<3; spin++){
            out[spin][p] += co*re[spin]-si*im[spin];
            out[spin==2 ? 3 : 4+spin][p] += co*im[spin]+si*re[spin];
          }
          if (!window){
            for (int spin=0; spin<2; spin++)
              out[6+spin][p] += co*re[3+spin]-si*im[3+spin];
          }
        }
      }
    }
  }
}

static void store_density(double **out, int size, int rank, double normalization,
                          double *****density, double *****imaginary, double *****edm)
{
  double ****blocks[] = {density[0], density[1], density[2], density[3],
                         imaginary[0], imaginary[1], edm ? edm[0] : NULL, edm ? edm[1] : NULL};
  int count = edm ? 8 : 6;
  for (int c=0; c<count; c++)
    MPI_Allreduce(MPI_IN_PLACE, out[c], size, MPI_DOUBLE, MPI_SUM, mpi_comm_level1);

  size_t p = 0;
  for (int a=1; a<=atomnum; a++){
    int rows = Spe_Total_CNO[WhatSpecies[a]];
    for (int h=0; h<=FNAN[a]; h++){
      int cols = Spe_Total_CNO[WhatSpecies[natn[a][h]]];
      if (rank==G2ID[a]){
        int local = F_G2M[a];
        for (int i=0; i<rows; i++){
          for (int c=0; c<count; c++){
            double *dst = blocks[c][local][h][i];
            const double *src = out[c]+p+(size_t)i*cols;
            for (int j=0; j<cols; j++) dst[j] = src[j]*normalization;
          }
          if (edm){
            memset(edm[2][local][h][i], 0, cols*sizeof(double));
            memset(edm[3][local][h][i], 0, cols*sizeof(double));
          }
        }
      }
      p += (size_t)rows*cols;
    }
  }
}

#pragma GCC optimize("O2")
double Band_DFT_NonCol(struct BandCache *cache,
                    char *mode,
                    int SCF_iter,
                    int knum_i, int knum_j, int knum_k,
		    int SpinP_switch,
		    double *****nh,
		    double *****ImNL,
		    double ****CntOLP,
		    double *****CDM,
		    double *****EDM,
		    double Eele0[2], double Eele1[2],
		    int *MP,
		    int *order_GA,
		    double *ko,
		    double *koS,
		    double ***EIGEN,
		    double *H1,
		    dcomplex *Hs11,
		    dcomplex *Hs22,
		    dcomplex *Hs12,
		    dcomplex **EVec1,
		    dcomplex *Ss,
		    dcomplex *Cs,
                    dcomplex *Hs,
		    dcomplex *Ss2,
		    dcomplex *Cs2,
                    dcomplex *Hs2,
		    int ***k_op,
		    int *T_k_op,
		    int **T_k_ID,
		    double *T_KGrids1,
		    double *T_KGrids2,
		    double *T_KGrids3,
                    int myworld1,
		    int *NPROCS_ID1,
		    int *Comm_World1,
		    int *NPROCS_WD1,
		    int *Comm_World_StartID1,
		    MPI_Comm *MPI_CommWD1,
                    int myworld2,
		    int *NPROCS_ID2,
		    int *NPROCS_WD2,
		    int *Comm_World2,
		    int *Comm_World_StartID2,
		    MPI_Comm *MPI_CommWD2)
{
  static int firsttime=1;
  int i, j, k, l, n, n2, wan, MaxN;
  int wanA, tnoA, wanB, tnoB;
  int MA_AN, GA_AN, GB_AN;
  int T_knum, S_knum, kloop, num_kloop0, max_num_kloop0;
  int *is2, *ie2, *My_NZeros, *SP_NZeros, *SP_Atoms;
  int size_H1, numprocs0, myid0, numprocs2, myid2, ID;
  double lumos, time0, k1, k2, k3, sum_weights, Num_State = 0.0;
  double tmp, My_Eele1[2], TZ;
  double TStime, TEtime, SiloopTime, EiloopTime, Stime, Etime;
  double times[9] = {0};
  char file_EV[YOUSO10];
  FILE *fp_EV;
  char buf[fp_bsize];          /* setvbuf */

  dtime(&TStime);

  MPI_Comm_size(mpi_comm_level1,&numprocs0);
  MPI_Comm_rank(mpi_comm_level1,&myid0);
  MPI_Barrier(mpi_comm_level1);

  /****************************************************
   find the number of basis functions, n
  ****************************************************/

  n = 0;
  for (i=1; i<=atomnum; i++){
    wanA  = WhatSpecies[i];
    n += Spe_Total_CNO[wanA];
  }
  n2 = n*2;

  /****************************************************
   find TZ
  ****************************************************/

  TZ = 0.0;
  for (i=1; i<=atomnum; i++){
    wan = WhatSpecies[i];
    TZ += Spe_Core_Charge[wan];
  }

  /***********************************************
     find the number of states to be solved
  ***********************************************/

  lumos = (double)(TZ-system_charge)*0.200;
  if (lumos<60.0) lumos = 200.0;
  MaxN = (TZ-system_charge) + (int)lumos;
  if (n2<MaxN) MaxN = n2;

  /***********************************************
     allocation of arrays
  ***********************************************/

  My_NZeros = malloc(3*(size_t)numprocs0*sizeof(*My_NZeros));
  if (!My_NZeros){
    fprintf(stderr, "Cannot allocate spinor distribution data.\n");
    MPI_Abort(mpi_comm_level1, EXIT_FAILURE);
    exit(EXIT_FAILURE);
  }
  SP_NZeros = My_NZeros+numprocs0;
  SP_Atoms = SP_NZeros+numprocs0;
  size_H1 = Get_OneD_HS_Col(0, nh[0], &tmp, MP, order_GA, My_NZeros, SP_NZeros, SP_Atoms);
  double *packed[8];
  packed[0] = calloc((size_t)size_H1, 8*sizeof(double));
  if (!packed[0]){
    fprintf(stderr, "Cannot allocate spinor density workspace.\n");
    MPI_Abort(mpi_comm_level1, EXIT_FAILURE);
    exit(EXIT_FAILURE);
  }
  for (int part=1; part<8; part++) packed[part] = packed[part-1]+size_H1;

  /* Accumulate only into the output requested by this call. */
  const int partial = strcasecmp(mode, "ParDM")==0;
  double *****density = partial ? ParDM : CDM;
  double *****imaginary = partial ? iParDM : iDM[0];
  double *window = partial ? malloc(sizeof(*window)*MaxN) : NULL;
  if (partial && !window){
    fprintf(stderr, "Cannot allocate the band occupation window.\n");
    MPI_Abort(mpi_comm_level1, EXIT_FAILURE);
    exit(EXIT_FAILURE);
  }

  double *axes[] = {T_KGrids1, T_KGrids2, T_KGrids3};
  T_knum = band_mesh(BAND_NONCOLLINEAR, knum_i, knum_j, knum_k, k_op, T_k_op, axes, &sum_weights);
  MPI_Comm_size(MPI_CommWD2[myworld2], &numprocs2);
  MPI_Comm_rank(MPI_CommWD2[myworld2], &myid2);
  max_num_kloop0 = band_distribute(T_knum, MPI_CommWD1[myworld1], myworld2,
                                  Comm_World_StartID2, T_k_ID[myworld1],
                                  &S_knum, &num_kloop0);
  const int multiple = max_num_kloop0>1;
  if (multiple){
    band_prepare(cache, SCF_iter, numprocs2==1 ? n : 0, n2, MaxN,
                 1, num_kloop0, mpi_comm_level1);
  }
  const int save = multiple && band_vectors_ready(cache);
  const int reuse_overlap = multiple && band_has_overlap(cache);

  is2 = (int*)malloc(sizeof(int)*numprocs2);
  ie2 = (int*)malloc(sizeof(int)*numprocs2);
  band_partition(MaxN, numprocs2, is2, ie2);

  /****************************************************
                      PrintMemory
  ****************************************************/

  if (firsttime && memoryusage_fileout) {
    PrintMemory("Band_DFT_NonCol: distribution", 3*(size_t)numprocs0*sizeof(int), NULL);
    PrintMemory("Band_DFT_NonCol: state ranges", 2*(size_t)numprocs2*sizeof(int), NULL);
    PrintMemory("Band_DFT_NonCol: spinor workspace", 8*(size_t)size_H1*sizeof(double), NULL);
  }

  MPI_Comm group = MPI_CommWD2[myworld2];
  BandGrid orbital = band_grid_open(group, my_prow, my_pcol, na_rows, na_cols,
                                   nblk, BAND_NONCOLLINEAR);
  BandGrid spinor = band_grid_open(group, my_prow2, my_pcol2, na_rows2, na_cols2,
                                  nblk2, BAND_NONCOLLINEAR);

  /* Before the density pass its accumulators can hold all seven
     Hamiltonian components and the overlap in real space. Gather them
     once per iteration, independent of the local number of k points. */
  double ****source[] = {nh[0], nh[1], nh[2], nh[3], ImNL[0], ImNL[1], ImNL[2], CntOLP};
  dcomplex *targets[] = {Hs11, Hs22, Hs12, Hs12, Hs11, Hs22, Hs12, Cs};
  const int build_overlap = multiple ? !reuse_overlap : SCF_iter==1;

  for (int density_pass=0; density_pass<=1; density_pass++){
    const int replay = density_pass && multiple && !save;
    const int solve = !density_pass || replay;
    /* During replay H1 is the only scratch buffer. Every rank must
       participate in its gathers, including those without a local slot. */
    const int steps = replay ? max_num_kloop0 : num_kloop0;
    if (!density_pass){
      for (int part=0; part<7+build_overlap; part++)
        Get_OneD_HS_Col(1, source[part], packed[part], MP, order_GA, My_NZeros, SP_NZeros, SP_Atoms);
    }
    else {
      for (int part=0; part<8; part++) memset(packed[part], 0, sizeof(double)*size_H1);
    }

    dtime(&SiloopTime);
    for (int slot=0; slot<steps; slot++){
      const int active = slot<num_kloop0;
      kloop = S_knum + (active ? slot : 0);
      k1 = T_KGrids1[kloop];
      k2 = T_KGrids2[kloop];
      k3 = T_KGrids3[kloop];

      dcomplex *v = save && active ? band_vectors(cache, 0, slot) : EVec1[0];
      if (solve){
        if (measure_time) dtime(&Stime);
        for (int part=0; part<7+build_overlap; part++){
          if (replay)
            Get_OneD_HS_Col(1, source[part], H1, MP, order_GA, My_NZeros, SP_NZeros, SP_Atoms);
          if (!active) continue;
          BandBlock block = {replay ? H1 : packed[part], targets[part], part>=3 && part<7};
          band_build(MP, order_GA, k1, k2, k3, &block, 1);
        }
        if (measure_time){
          dtime(&Etime);
          times[2] += Etime-Stime;
          Stime = Etime;
        }
        if (active && (multiple || build_overlap)){
          dcomplex *saved_s = multiple ? band_overlap(cache, slot) : NULL;
          if (build_overlap){
            band_solve_complex(&orbital, BAND_OVERLAP, n, n, Cs, &ko[1], Ss);
            band_overlap_basis(n, Ss, ko, NULL, BAND_NONCOLLINEAR);
            if (saved_s) memcpy(saved_s, Ss, sizeof(*Ss)*(size_t)n*n);
          }
          else memcpy(Ss, saved_s, sizeof(*Ss)*(size_t)n*n);
          Overlap_Band_NC_Ss2(Ss, Ss2, group);
        }
        if (measure_time){
          dtime(&Etime);
          times[1] += Etime-Stime;
          Stime = Etime;
        }

        if (active){
          for (int part=0; part<3; part++) band_transform_block(n, Ss, targets[part], Cs);
          if (measure_time){
            dtime(&Etime);
            times[3] += Etime-Stime;
            Stime = Etime;
          }
          Hamiltonian_Band_NC_Hs2(Hs11, Hs22, Hs12, Hs2, group);
          band_solve_complex(&spinor, BAND_HAMILTONIAN, n2, MaxN, Hs2, &ko[1], Cs2);
          if (2<=level_stdout){
            for (l=1; l<=MaxN; l++)
              printf("  Eigenvalues of Kohn-Sham %2d  %.12e\n", l, ko[l]);
          }
          if (!density_pass) memcpy(EIGEN[0][kloop]+1, ko+1, sizeof(double)*MaxN);
          if (measure_time){
            dtime(&Etime);
            times[4] += Etime-Stime;
            Stime = Etime;
          }

          if (!multiple || save || density_pass){
            band_back_transform(n2, MaxN, Cs2, Ss2, Hs2, descC2, descS2, descH2);
            band_collect_vectors(&spinor, group, n2, MaxN, is2, ie2, Hs2, v, firsttime);
          }
          if (measure_time){
            dtime(&Etime);
            times[5] += Etime-Stime;
          }
        }
      }

      if (density_pass && active){
        if (measure_time) dtime(&Stime);
        accumulate_density(n, MP, is2[myid2], ie2[myid2], k1, k2, k3,
                           EIGEN[0][kloop], v, packed, window);
        if (measure_time){
          dtime(&Etime);
          times[8] += Etime-Stime;
        }
      }
    }
    if (density_pass){
      store_density(packed, size_H1, myid0, 1.0/sum_weights, density, imaginary,
                    partial ? NULL : EDM);
    }
    else {
      if (measure_time) dtime(&Stime);
      for (kloop=0; kloop<T_knum; kloop++){
        ID = Comm_World_StartID1[0] + T_k_ID[myworld1][kloop];
        MPI_Bcast(EIGEN[0][kloop], MaxN+1, MPI_DOUBLE, ID, mpi_comm_level1);
      }
      if (measure_time){
        dtime(&Etime);
        times[6] += Etime-Stime;
        Stime = Etime;
      }
      Num_State = band_occupations(T_knum, MaxN, EIGEN[0], T_k_op, sum_weights, TZ, Eele0);
      if (2<=level_stdout){
        printf("myid0=%2d ChemP=%lf, Eele0[0]=%lf, Eele0[1]=%lf\n",myid0,ChemP,Eele0[0],Eele0[1]);
      }
      if (measure_time){
        dtime(&Etime);
        times[7] += Etime-Stime;
      }
    }

    dtime(&EiloopTime);
    if (myid0==Host_ID && 0<level_stdout){
      printf("<Band_DFT>  %s, time=%lf\n", density_pass ? "DM" : "Eigen", EiloopTime-SiloopTime);
      fflush(stdout);
    }
  }
  band_grid_close(&spinor);
  band_grid_close(&orbital);

  /****************************************************
                       bond-energies
  ****************************************************/

  if ( strcasecmp(mode,"scf")==0 ){

    My_Eele1[0] = 0.0;
    for (MA_AN=1; MA_AN<=Matomnum; MA_AN++){
      GA_AN = M2G[MA_AN];
      wanA = WhatSpecies[GA_AN];
      tnoA = Spe_Total_CNO[wanA];

      for (j=0; j<=FNAN[GA_AN]; j++){
	GB_AN = natn[GA_AN][j];
	wanB = WhatSpecies[GB_AN];
	tnoB = Spe_Total_CNO[wanB];

	/* non-spin-orbit coupling and non-LDA+U */
	if (SO_switch==0 && Hub_U_switch==0 && Constraint_NCS_switch==0
	    && Zeeman_NCS_switch==0 && Zeeman_NCO_switch==0){
	  for (k=0; k<tnoA; k++){
	    for (l=0; l<tnoB; l++){
	      My_Eele1[0] = My_Eele1[0]
		+ CDM[0][MA_AN][j][k][l]*nh[0][MA_AN][j][k][l]
		+ CDM[1][MA_AN][j][k][l]*nh[1][MA_AN][j][k][l]
		+ 2.0*CDM[2][MA_AN][j][k][l]*nh[2][MA_AN][j][k][l]
		- 2.0*CDM[3][MA_AN][j][k][l]*nh[3][MA_AN][j][k][l];
	    }
	  }
	}

	/* spin-orbit coupling or LDA+U */
	else {
	  for (k=0; k<tnoA; k++){
	    for (l=0; l<tnoB; l++){
	      My_Eele1[0] = My_Eele1[0]
		+ CDM[0][MA_AN][j][k][l]*nh[0][MA_AN][j][k][l]
		- iDM[0][0][MA_AN][j][k][l]*ImNL[0][MA_AN][j][k][l]
		+ CDM[1][MA_AN][j][k][l]*nh[1][MA_AN][j][k][l]
		- iDM[0][1][MA_AN][j][k][l]*ImNL[1][MA_AN][j][k][l]
		+ 2.0*CDM[2][MA_AN][j][k][l]*nh[2][MA_AN][j][k][l]
		- 2.0*CDM[3][MA_AN][j][k][l]*(nh[3][MA_AN][j][k][l]
					      +ImNL[2][MA_AN][j][k][l]);
	    }
	  }
	}

      }
    }

    /* MPI, My_Eele1 */

    MPI_Barrier(mpi_comm_level1);
    MPI_Allreduce(&My_Eele1[0], &Eele1[0], 1, MPI_DOUBLE, MPI_SUM, mpi_comm_level1);
    Eele1[1] = 0.0;

    if (3<=level_stdout && myid0==Host_ID){
      printf("Eele00=%15.12f Eele01=%15.12f\n",Eele0[0],Eele0[1]);
      printf("Eele10=%15.12f Eele11=%15.12f\n",Eele1[0],Eele1[1]);
    }

    /****************************************************
                        output
    ****************************************************/

    if (myid0==Host_ID){

      strcpy(file_EV,".EV");
      fnjoint(filepath,filename,file_EV);

      if ((fp_EV = fopen(file_EV,"w")) != NULL){

	setvbuf(fp_EV,buf,_IOFBF,fp_bsize);  /* setvbuf */

	fprintf(fp_EV,"\n");
	fprintf(fp_EV,"***********************************************************\n");
	fprintf(fp_EV,"***********************************************************\n");
	fprintf(fp_EV,"           Eigenvalues (Hartree) of SCF KS-eq.           \n");
	fprintf(fp_EV,"***********************************************************\n");
	fprintf(fp_EV,"***********************************************************\n\n");
	fprintf(fp_EV,"   Chemical Potential (Hartree) = %18.14f\n",ChemP);
	fprintf(fp_EV,"   Number of States             = %18.14f\n",Num_State);
	fprintf(fp_EV,"   Eigenvalues\n\n");

	for (kloop=0; kloop<T_knum; kloop++){

	  if (0<T_k_op[kloop]){

	    fprintf(fp_EV,"\n");
	    fprintf(fp_EV,"   kloop=%i\n",kloop);
	    fprintf(fp_EV,"   k1=%10.5f k2=%10.5f k3=%10.5f\n\n",
		    T_KGrids1[kloop],T_KGrids2[kloop],T_KGrids3[kloop]);

	    for (l=1; l<=MaxN; l++){
	      fprintf(fp_EV,"%5d  %18.14f\n",l,EIGEN[0][kloop][l]);
	    }
	  }
	}
	fclose(fp_EV);
      }
      else{
        fprintf(stderr, "Cannot write %s.\n", file_EV);
      }
    }

  } // end of if ( strcasecmp(mode,"scf")==0 ){

  /****************************************************
                       free arrays
  ****************************************************/

  free(My_NZeros);
  free(window);
  free(packed[0]);
  free(is2);
  free(ie2);

  /* for PrintMemory and allocation */
  firsttime=0;

  /* for elapsed time */

  if (measure_time){
    for (i=1; i<=8; i++) printf("myid0=%2d time%d=%.6g\n",myid0,i,times[i]);
    fflush(stdout);
  }

  MPI_Barrier(mpi_comm_level1);
  dtime(&TEtime);
  time0 = TEtime - TStime;
  return time0;
}
