/**********************************************************************
  Poisson.c:
  
     Poisson.c is a subrutine to solve Poisson's equation using
     fast Fourier transformation.

  Log of Poisson.c:

     22/Nov/2001  Released by T. Ozaki
     06/Apr/2012  Rewritten by T. Ozaki

***********************************************************************/

#define  measure_time   0

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include "openmx_common.h"
#include "fft_grid.h"
#include "mpi.h"
#include <stdint.h>
#include <string.h>
#include "fft_lines.h"
#include "grid_transfer.h"

double Poisson(int fft_charge_flag,
               double *ReRhok, double *ImRhok)
{ 
  int k1,k2,k3;
  int N2D,GNs,GN,BN_CB,BN_AB;
  int N3[4];
  double time0;
  double TStime,TEtime,etime;
  int numprocs,myid,tag=999,ID,IDS,IDR;
  MPI_Status stat;
  MPI_Request request;

  /* MPI */
  MPI_Comm_size(mpi_comm_level1,&numprocs);
  MPI_Comm_rank(mpi_comm_level1,&myid);

  if (MYID_MPI_COMM_WORLD==Host_ID && myid==Host_ID && 0<level_stdout){
    printf("<Poisson>  Poisson's equation using FFT...\n");
  }

  MPI_Barrier(mpi_comm_level1);
  dtime(&TStime);

  /****************************************************
            FFT of difference charge density 
  ****************************************************/

  if (fft_charge_flag<=1 && scf_coulomb_cutoff_CoreHole==1){
    etime = FFT_Density(5,ReRhok,ImRhok);
  }
  else if (fft_charge_flag==1 || fft_charge_flag==2){
    etime = FFT_Density(0,ReRhok,ImRhok);
  }

  /****************************************************
                       4*PI/G2/N^3
  ****************************************************/

  const int cutoff = (scf_coulomb_cutoff==1 && fft_charge_flag!=2) || fft_charge_flag==11;
  Apply_CB_Coulomb_Kernel(ReRhok, ImRhok, cutoff ? 0.5*Shortest_CellVec : 0.0,
                          myid, numprocs);

  /****************************************************
        find the Hartree potential in real space
  ****************************************************/
  
  Get_Value_inReal(0,dVHart_Grid_B,dVHart_Grid_B,ReRhok,ImRhok);

  /*  
  {
    int i,j,k;

    j = Ngrid2/2;
    k = Ngrid3/2;
  
    for (i=0; i<Ngrid1; i++){
      GN = i*Ngrid2*Ngrid3 + j*Ngrid2 + k;    
      printf("%3d %15.12f\n",i,dVHart_Grid_B[GN]);
    }
  }
  */

  /****************************************************
    if (fft_charge_flag==2),
    copy the difference charge Hartree potential
    to dVHart_Periodic_Grid_B.
  ****************************************************/

  if (fft_charge_flag==2){

    for (BN_AB=0; BN_AB<My_NumGridB_AB; BN_AB++){
      dVHart_Periodic_Grid_B[BN_AB] = dVHart_Grid_B[BN_AB];
    }
  }

  /****************************************************
   Periodic part of dVHart potential is added 
   to dVHart_Grid in the core hole calculation.
  ****************************************************/

  if (fft_charge_flag<=1 && scf_coulomb_cutoff_CoreHole==1){

    for (BN_AB=0; BN_AB<My_NumGridB_AB; BN_AB++){
      dVHart_Grid_B[BN_AB] += dVHart_Periodic_Grid_B[BN_AB];
    }
  }

  /* for time */
  MPI_Barrier(mpi_comm_level1);
  dtime(&TEtime);
  time0 = TEtime - TStime;
  return time0;
}




/* The SCF driver enters the distributed transforms on the MPI thread.
   Plans for equal line lengths and directions share one aligned pair
   of buffers. No data or partition map is cached. */
static struct {
  int length[3];
  fftw_complex *in, *out;
  fftw_plan plan[2][3];
} lines;

void Free_Grid_FFT(void)
{
  for (int d=0; d<2; d++)
    for (int a=0; a<3; a++)
      if (lines.plan[d][a]) fftw_destroy_plan(lines.plan[d][a]);
  if (lines.in) fftw_free(lines.in);
  if (lines.out) fftw_free(lines.out);
  memset(&lines,0,sizeof(lines));
}

static void fft_error(void)
{
  fprintf(stderr,"Invalid FFT dimensions or unavailable workspace.\n");
  MPI_Abort(mpi_comm_level1,EXIT_FAILURE);
  exit(EXIT_FAILURE);
}

static GridLine fft_line(int axis, int direction, const int dims[3])
{
  if (axis<1 || axis>3 || (direction!=FFTW_FORWARD && direction!=FFTW_BACKWARD)) fft_error();
  if (dims[axis-1]<1) fft_error();
  if (memcmp(lines.length,dims,sizeof(lines.length))){
    Free_Grid_FFT();
    size_t largest = 0;
    for (int i=0; i<3; i++){
      if (dims[i]<0) fft_error();
      if (largest<(size_t)dims[i]) largest = dims[i];
    }
    if (largest>SIZE_MAX/sizeof(fftw_complex)) fft_error();
    lines.in = fftw_malloc(largest*sizeof(fftw_complex));
    lines.out = fftw_malloc(largest*sizeof(fftw_complex));
    if (!lines.in || !lines.out) fft_error();
    memcpy(lines.length,dims,sizeof(lines.length));
  }

  int length = dims[axis-1], index = 0;
  while (index<axis-1 && dims[index]!=length) ++index;
  fftw_plan *plan = &lines.plan[direction==FFTW_BACKWARD][index];
  if (!*plan){
    *plan = fftw_plan_dft_1d(length,lines.in,lines.out,direction,FFTW_ESTIMATE);
    if (!*plan) fft_error();
  }
  return (GridLine){length,lines.in,lines.out,*plan};
}

GridLine Grid_FFT_Line(int axis, int direction)
{
  const int dims[] = {Ngrid1,Ngrid2,Ngrid3};
  return fft_line(axis,direction,dims);
}

/* Electrode potentials and boundary currents use the same normalized
   forward transform of a transverse plane. */
void Grid_FFT_Plane(dcomplex **rows, int n2, int n3)
{
  const int dims[] = {Ngrid1,n2,n3};
  GridLine c = fft_line(3,FFTW_FORWARD,dims);
  for (int j=0; j<n2; j++) apply_complex_line(c,rows[j],rows[j]);
  GridLine b = fft_line(2,FFTW_FORWARD,dims);
  double scale = 1.0/((double)n2*n3);
  for (int k=0; k<n3; k++) apply_complex_column(b,rows,rows,k,scale);
}

/* A complete line is packed before either output is touched. */
void Grid_FFT_Axis(int direction, int axis, double **src, double **dst)
{
  const int sizes[] = {My_NumGridB_CB,My_NumGridB_CA,My_NumGridB_AB};
  GridLine line = Grid_FFT_Line(axis,direction);
  int points = sizes[axis-1];
  if (points<0 || points%line.length) fft_error();
  for (int offset=0; offset<points; offset+=line.length)
    apply_grid_line(line,src[0]+offset,src[1]+offset,
                    dst[0]+offset,dst[1] ? dst[1]+offset : NULL);
}

static size_t fft_work_size(void)
{
  int n = My_NumGridB_AB>My_NumGridB_CB ? My_NumGridB_AB : My_NumGridB_CB;
  return n>0 ? (size_t)n : 1;
}

static double *fft_scratch(size_t count)
{
  double *work = count<=SIZE_MAX/sizeof(double) ? malloc(count*sizeof(double)) : NULL;
  if (!work) fft_error();
  return work;
}

/* A transpose must finish reading its source before writing an
   overlapping output. Compare byte distances without forming end
   pointers beyond either array. */
static int overlap_fields(double *a, size_t na, double *b, size_t nb)
{
  if (!a || !b || !na || !nb) return 0;
  uintptr_t x = (uintptr_t)a, y = (uintptr_t)b;
  return x<=y ? (y-x)/sizeof(*a)<na : (x-y)/sizeof(*b)<nb;
}

/* Both transforms use AB <-> CA <-> CB. Only the 3D transform acts
   on the first lattice axis. The 2D forward transform receives two
   caller-owned scratch fields and leaves the CA result in the first. */
static void transform_grid(int direction, int axes, double **src, double **dst,
                           double **scratch)
{
  const GridRoute ab = {NN_B_AB2CA_S,ID_NN_B_AB2CA_S,Num_Snd_Grid_B_AB2CA,
                        GP_B_AB2CA_S,Index_Snd_Grid_B_AB2CA};
  const GridRoute ca_in = {NN_B_AB2CA_R,ID_NN_B_AB2CA_R,Num_Rcv_Grid_B_AB2CA,
                           GP_B_AB2CA_R,Index_Rcv_Grid_B_AB2CA};
  const GridRoute ca_out = {NN_B_CA2CB_S,ID_NN_B_CA2CB_S,Num_Snd_Grid_B_CA2CB,
                            GP_B_CA2CB_S,Index_Snd_Grid_B_CA2CB};
  const GridRoute cb = {NN_B_CA2CB_R,ID_NN_B_CA2CB_R,Num_Rcv_Grid_B_CA2CB,
                        GP_B_CA2CB_R,Index_Rcv_Grid_B_CA2CB};
  int forward = direction==FFTW_FORWARD;
  GridMap first = {forward ? ab : cb,forward ? ca_in : ca_out,My_NumGridB_CA};
  GridMap last = {forward ? ca_out : ca_in,forward ? cb : ab,
                  forward ? My_NumGridB_CB : My_NumGridB_AB};
  /* A real-space output can be shorter than CA, or lack an imaginary
     field. Reserve just the missing temporary rows in these cases. */
  size_t width = fft_work_size(), ca = My_NumGridB_CA;
  /* A transverse transform has no first-axis FFT to separate its
     source and destination. Keep the transpose out of place. */
  int separate = 0;
  if (axes==2){
    size_t input = forward ? My_Max_NumGridB : My_NumGridB_CB;
    size_t output = forward ? My_Max_NumGridB : My_NumGridB_AB;
    for (int i=0; i<2; i++)
      for (int j=0; j<2; j++)
        separate |= overlap_fields(src[i],input,dst[j],output);
    if (forward && separate){
      scratch = NULL;
      if (ca>width) width = ca;
    }
  }
  size_t count = scratch ? 0 : 2*width;
  double *middle[2];
  for (int k=0; k<2; k++){
    middle[k] = forward || (!separate && My_NumGridB_CA<=My_NumGridB_AB) ? dst[k] : NULL;
    if (!middle[k]) count += ca;
  }
  double *storage = count ? fft_scratch(count) : NULL, *work[2];
  size_t used = 0;
  for (int k=0; k<2; k++){
    work[k] = scratch ? scratch[k] : storage+used;
    if (!scratch) used += width;
    if (!middle[k] && ca){
      middle[k] = storage+used;
      used += ca;
    }
  }

  GridMemory memory = {0};
  if (forward || axes==3) Grid_FFT_Axis(direction,forward ? 3 : 1,src,work);
  Grid_Transfer(first,2,forward || axes==3 ? work : src,middle,&memory);
  int direct = forward && axes==2;
  Grid_FFT_Axis(direction,2,middle,direct ? work : middle);
  Grid_Transfer(last,2,direct ? work : middle,direct ? dst : work,&memory);
  if (!direct) Grid_FFT_Axis(direction,forward ? 1 : 3,work,dst);
  free(storage);
  static int firsttime = 1;
  if (firsttime){
    PrintMemory("Poisson: transpose buffers",memory.bytes,NULL);
    PrintMemory("Poisson: MPI requests",memory.requests,NULL);
    firsttime = 0;
  }
}

void FFT_Poisson(double *re, double *im, double *rk, double *ik)
{
  double *in[] = {re,im}, *out[] = {rk,ik};
  transform_grid(FFTW_FORWARD,3,in,out,NULL);
}

/* Inverse transforms preserve both reciprocal fields. Only the AB
   output extent is required, even on ranks with a larger CA partition. */
static void inverse_grid(int axes, double *re, double *im, double *rk, double *ik)
{
  double *in[] = {rk,ik}, *out[] = {re,im};
  transform_grid(FFTW_BACKWARD,axes,in,out,NULL);
}

void Inverse_FFT_Poisson(double *re, double *im, double *rk, double *ik)
{
  inverse_grid(3,re,im,rk,ik);
}

void Get_Value_inReal(int complex_flag, double *re, double *im, double *rk, double *ik)
{
  inverse_grid(3,re,complex_flag ? im : NULL,rk,ik);
}

/* Transport uses a transverse transform, originally implemented by
   Mitsuaki Kawamura. The caller supplies the normalization. */
void FFT2D_Poisson(double *re, double *im, double *rk, double *ik)
{
  double *in[] = {re,im}, *out[] = {rk,ik};
  transform_grid(FFTW_FORWARD,2,in,out,in);
}

void Get_Value_inReal2D(int complex_flag, double *re, double *im, double *rk, double *ik)
{
  inverse_grid(2,re,complex_flag ? im : NULL,rk,ik);
}

double FFT_Density(int den_flag,
                   double *ReRhok, double *ImRhok)
{
  int BN_AB;
  int numprocs,myid;
  double *ReRhor,*ImRhor;
  double TStime,TEtime,time0;

  MPI_Comm_size(mpi_comm_level1,&numprocs);
  MPI_Comm_rank(mpi_comm_level1,&myid);

  MPI_Barrier(mpi_comm_level1);
  dtime(&TStime);

  if (11<den_flag){
    printf("invalid den_flag for FFT_Density\n");
    MPI_Finalize();
    exit(0);
  }

  /* allocation of arrays */

  size_t width = fft_work_size();
  ReRhor = fft_scratch(2*width);
  ImRhor = ReRhor+width;

  /* set ReRhor and ImRhor */

  switch(den_flag) {

    case 0:
       
      for (BN_AB=0; BN_AB<My_NumGridB_AB; BN_AB++){
        ReRhor[BN_AB] = Density_Grid_B[0][BN_AB] + Density_Grid_B[1][BN_AB] - 2.0*ADensity_Grid_B[BN_AB]; 
        ImRhor[BN_AB] = 0.0;
      }
      
    break;

    case 1:

      for (BN_AB=0; BN_AB<My_NumGridB_AB; BN_AB++){
        ReRhor[BN_AB] = Density_Grid_B[0][BN_AB];
        ImRhor[BN_AB] = 0.0;
      }

    break;

    case 2:

      for (BN_AB=0; BN_AB<My_NumGridB_AB; BN_AB++){
        ReRhor[BN_AB] = Density_Grid_B[1][BN_AB];
        ImRhor[BN_AB] = 0.0;
      }

    break;

    case 3:

      for (BN_AB=0; BN_AB<My_NumGridB_AB; BN_AB++){
        ReRhor[BN_AB] = 2.0*ADensity_Grid_B[BN_AB];
        ImRhor[BN_AB] = 0.0;
      }

    break;

    case 4:

      for (BN_AB=0; BN_AB<My_NumGridB_AB; BN_AB++){
        ReRhor[BN_AB] = Density_Grid_B[2][BN_AB];
        ImRhor[BN_AB] = Density_Grid_B[3][BN_AB];
      }

    break;

    case 5:

      for (BN_AB=0; BN_AB<My_NumGridB_AB; BN_AB++){
        ReRhor[BN_AB] = Density_Grid_B[0][BN_AB] + Density_Grid_B[1][BN_AB] - Density_Periodic_Grid_B[BN_AB];
        ImRhor[BN_AB] = 0.0;
      }

    break;

    case 6:

      for (BN_AB=0; BN_AB<My_NumGridB_AB; BN_AB++){
        ReRhor[BN_AB] = Vpot_Grid_B[0][BN_AB];
        ImRhor[BN_AB] = 0.0;
      }

    break;

    case 7:

      for (BN_AB=0; BN_AB<My_NumGridB_AB; BN_AB++){
        ReRhor[BN_AB] = Vpot_Grid_B[1][BN_AB];
        ImRhor[BN_AB] = 0.0;
      }

    break;

    case 8:

      for (BN_AB=0; BN_AB<My_NumGridB_AB; BN_AB++){
        ReRhor[BN_AB] = Vpot_Grid_B[2][BN_AB];
        ImRhor[BN_AB] = Vpot_Grid_B[3][BN_AB];
      }

    break;

    case 9:

      for (BN_AB=0; BN_AB<My_NumGridB_AB; BN_AB++){
        ReRhor[BN_AB] = Density_Grid_B[0][BN_AB] + PCCDensity_Grid_B[0][BN_AB];
        ImRhor[BN_AB] = 0.0;
      }

    break;

    case 10:

      for (BN_AB=0; BN_AB<My_NumGridB_AB; BN_AB++){
        ReRhor[BN_AB] = Density_Grid_B[1][BN_AB] + PCCDensity_Grid_B[1][BN_AB];
        ImRhor[BN_AB] = 0.0;
      }

    break;

    case 11:

      for (BN_AB=0; BN_AB<My_NumGridB_AB; BN_AB++){
        ReRhor[BN_AB] = Density_Grid_B[0][BN_AB] + Density_Grid_B[1][BN_AB] + 2.0*PCCDensity_Grid_B[0][BN_AB];
        ImRhor[BN_AB] = 0.0;
      }

    break;
  }

  /* These input arrays are disposable once the density is transformed. */

  double *work[] = {ReRhor,ImRhor}, *output[] = {ReRhok,ImRhok};
  transform_grid(FFTW_FORWARD,3,work,output,work);
  free(ReRhor);

  /* for time */
  MPI_Barrier(mpi_comm_level1);
  dtime(&TEtime);
  time0 = TEtime - TStime;
  return time0;
}
