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
#include <fftw3.h> 

void Inverse_FFT_Poisson(double *ReRhor, double *ImRhor, 
                         double *ReRhok, double *ImRhok);

void FFT_Poisson(double *ReRhor, double *ImRhor, 
                 double *ReRhok, double *ImRhok);  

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




/* Each transform reads a complete line before writing its result, so
   the source and destination may refer to the same arrays. */
static void FFT_Axis(int direction, int axis, int myid,
                     fftw_complex *in, fftw_complex *out,
                     const double *src_re, const double *src_im,
                     double *dst_re, double *dst_im)
{
  const int lengths[] = {Ngrid1, Ngrid2, Ngrid3};
  const int sizes[] = {My_NumGridB_CB, My_NumGridB_CA, My_NumGridB_AB};
  const int length = lengths[axis-1], points = sizes[axis-1];
  double start, end;
  if (measure_time) dtime(&start);
  fftw_plan plan = fftw_plan_dft_1d(length,in,out,direction,FFTW_ESTIMATE);
  if (!plan){
    fprintf(stderr, "Cannot plan FFT axis %d.\n", axis);
    MPI_Abort(mpi_comm_level1, EXIT_FAILURE);
    exit(EXIT_FAILURE);
  }
  for (int offset=0; offset<points; offset+=length){
    for (int i=0; i<length; i++){
      in[i][0] = src_re[offset+i];
      in[i][1] = src_im[offset+i];
    }
    fftw_execute(plan);
    for (int i=0; i<length; i++){
      dst_re[offset+i] = out[i][0];
      dst_im[offset+i] = out[i][1];
    }
  }
  fftw_destroy_plan(plan);
  if (axis==(direction==FFTW_FORWARD ? 1 : 3)) fftw_cleanup();
  if (measure_time){
    dtime(&end);
    printf("myid=%2d  Time %sFFT-%c  = %.12e\n", myid,
           direction==FFTW_FORWARD ? "" : "Inverse ", 'A'+axis-1, end-start);
  }
}


typedef struct {
  int peers;
  int *rank, *offset, *count, **index;
} FFT_Map;

/* A local copy needs no communication buffer. Keep the original offsets
   for remote peers, dropping any trailing local segment. */
static int buffered_peers(FFT_Map map, int rank)
{
  return map.peers - (map.peers>0 && map.rank[map.peers-1]==rank);
}

static void transpose_grid(FFT_Map send, FFT_Map recv, int myid,
                           const double *src_re, const double *src_im,
                           double *dst_re, double *dst_im)
{
  const int tag = 999;
  double start, end;
  if (measure_time){
    MPI_Barrier(mpi_comm_level1);
    dtime(&start);
  }

  const int sends = buffered_peers(send,myid), receives = buffered_peers(recv,myid);
  size_t ns = send.offset[sends], nr = recv.offset[receives];
  double *out = ns ? malloc(2*ns*sizeof(*out)) : NULL;
  double *in = nr ? malloc(2*nr*sizeof(*in)) : NULL;
  int capacity = sends + receives;
  MPI_Request *requests = capacity ? malloc(sizeof(*requests)*capacity) : NULL;
  if ((ns && !out) || (nr && !in) || (capacity && !requests)){
    fprintf(stderr, "Cannot allocate FFT transpose buffers.\n");
    MPI_Abort(mpi_comm_level1, EXIT_FAILURE);
    exit(EXIT_FAILURE);
  }

  int pending = 0;
  for (int p=0; p<recv.peers; p++){
    int r = recv.rank[p];
    if (r==myid) continue;
    MPI_Irecv(in+2*(size_t)recv.offset[p], 2*recv.count[r], MPI_DOUBLE,
              r, tag, mpi_comm_level1, &requests[pending++]);
  }
  for (int p=0; p<send.peers; p++){
    int r = send.rank[p];
    if (r==myid) continue;
    double *buffer = out+2*(size_t)send.offset[p];
    for (int i=0; i<send.count[r]; i++){
      int src = send.index[r][i];
      buffer[2*i] = src_re[src];
      buffer[2*i+1] = src_im[src];
    }
    MPI_Isend(buffer, 2*send.count[r], MPI_DOUBLE, r, tag,
              mpi_comm_level1, &requests[pending++]);
  }
  if (pending) MPI_Waitall(pending, requests, MPI_STATUSES_IGNORE);
  for (int p=0; p<recv.peers; p++){
    int r = recv.rank[p];
    for (int i=0; i<recv.count[r]; i++){
      int dst = recv.index[r][i];
      if (r==myid){
        int src = send.index[r][i];
        dst_re[dst] = src_re[src];
        dst_im[dst] = src_im[src];
      }
      else {
        size_t offset = 2*((size_t)recv.offset[p]+i);
        dst_re[dst] = in[offset];
        dst_im[dst] = in[offset+1];
      }
    }
  }
  free(requests);
  free(in);
  free(out);
  if (measure_time){
    MPI_Barrier(mpi_comm_level1);
    dtime(&end);
    printf("myid=%2d  FFT transpose time = %.12e\n", myid, end-start);
  }
}

/* The inverse traverses the same two communication maps in reverse.
   Both arrays must accommodate the intermediate CA partition. */
static void transform_grid(int direction, const double *src_re, const double *src_im,
                           double *work_re, double *work_im, double *dst_re, double *dst_im)
{
  static int firsttime = 1;
  int myid;
  MPI_Comm_rank(mpi_comm_level1, &myid);
  const FFT_Map ab = {NN_B_AB2CA_S, ID_NN_B_AB2CA_S, GP_B_AB2CA_S,
                      Num_Snd_Grid_B_AB2CA, Index_Snd_Grid_B_AB2CA};
  const FFT_Map ca_recv = {NN_B_AB2CA_R, ID_NN_B_AB2CA_R, GP_B_AB2CA_R,
                           Num_Rcv_Grid_B_AB2CA, Index_Rcv_Grid_B_AB2CA};
  const FFT_Map ca_send = {NN_B_CA2CB_S, ID_NN_B_CA2CB_S, GP_B_CA2CB_S,
                           Num_Snd_Grid_B_CA2CB, Index_Snd_Grid_B_CA2CB};
  const FFT_Map cb = {NN_B_CA2CB_R, ID_NN_B_CA2CB_R, GP_B_CA2CB_R,
                      Num_Rcv_Grid_B_CA2CB, Index_Rcv_Grid_B_CA2CB};
  int forward = direction==FFTW_FORWARD;
  size_t bytes = sizeof(fftw_complex)*List_YOUSO[17];
  fftw_complex *in = fftw_malloc(bytes), *out = fftw_malloc(bytes);
  if (!in || !out){
    fprintf(stderr, "Cannot allocate FFT line buffers.\n");
    MPI_Abort(mpi_comm_level1, EXIT_FAILURE);
    exit(EXIT_FAILURE);
  }
  FFT_Axis(direction, forward ? 3 : 1, myid, in, out, src_re, src_im, work_re, work_im);
  transpose_grid(forward ? ab : cb, forward ? ca_recv : ca_send, myid,
                 work_re, work_im, dst_re, dst_im);
  FFT_Axis(direction, 2, myid, in, out, dst_re, dst_im, dst_re, dst_im);
  transpose_grid(forward ? ca_send : ca_recv, forward ? cb : ab, myid,
                 dst_re, dst_im, work_re, work_im);
  FFT_Axis(direction, forward ? 1 : 3, myid, in, out, work_re, work_im, dst_re, dst_im);
  fftw_free(in);
  fftw_free(out);
  if (firsttime){
    int ab_count = buffered_peers(ab,myid), cb_count = buffered_peers(cb,myid);
    int incoming = buffered_peers(ca_recv,myid), outgoing = buffered_peers(ca_send,myid);
    size_t a = (size_t)ab.offset[ab_count] + ca_recv.offset[incoming];
    size_t b = (size_t)cb.offset[cb_count] + ca_send.offset[outgoing];
    int na = ab_count + incoming, nb = cb_count + outgoing;
    PrintMemory("Poisson: transpose buffers", 2*sizeof(double)*(a>b ? a : b), NULL);
    PrintMemory("Poisson: MPI requests", sizeof(MPI_Request)*(na>nb ? na : nb), NULL);
    firsttime = 0;
  }
}

/* The first transform can write directly to scratch. The second
   transpose may need more rows than the original input partition. */
static void transform_preserving_input(int direction, const double *src_re,
                                       const double *src_im, double *dst_re, double *dst_im)
{
  const size_t count = My_Max_NumGridB ? My_Max_NumGridB : 1;
  double *work = malloc(2*count*sizeof(*work));
  if (!work){
    fprintf(stderr, "Cannot allocate FFT workspace.\n");
    MPI_Abort(mpi_comm_level1, EXIT_FAILURE);
    exit(EXIT_FAILURE);
  }
  transform_grid(direction, src_re, src_im, work, work+count, dst_re, dst_im);
  free(work);
}

void FFT_Poisson(double *ReRhor, double *ImRhor, double *ReRhok, double *ImRhok)
{
  transform_preserving_input(FFTW_FORWARD, ReRhor, ImRhor, ReRhok, ImRhok);
}

void Inverse_FFT_Poisson(double *ReRhor, double *ImRhor, double *ReRhok, double *ImRhok)
{
  transform_preserving_input(FFTW_BACKWARD, ReRhok, ImRhok, ReRhor, ImRhor);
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

  ReRhor = (double*)malloc(sizeof(double)*My_Max_NumGridB); 
  ImRhor = (double*)malloc(sizeof(double)*My_Max_NumGridB); 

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

  transform_grid(FFTW_FORWARD, ReRhor, ImRhor, ReRhor, ImRhor, ReRhok, ImRhok);

  /* freeing of arrays */

  free(ReRhor);
  free(ImRhor);

  /* for time */
  MPI_Barrier(mpi_comm_level1);
  dtime(&TEtime);
  time0 = TEtime - TStime;
  return time0;
}






void Get_Value_inReal(int complex_flag,
                      double *ReVr, double *ImVr, 
                      double *ReVk, double *ImVk)
{
  int BN_AB;
  double *ReTmpr,*ImTmpr;

  /* allocation of arrays */

  ReTmpr = (double*)malloc(sizeof(double)*My_Max_NumGridB); 
  ImTmpr = (double*)malloc(sizeof(double)*My_Max_NumGridB); 

  /* call Inverse_FFT_Poisson */
 
  Inverse_FFT_Poisson(ReTmpr, ImTmpr, ReVk, ImVk);

  /* copy ReTmpr and ImTmpr into ReVr and ImVr */

  if (complex_flag==0){

    for (BN_AB=0; BN_AB<My_NumGridB_AB; BN_AB++){
      ReVr[BN_AB] = ReTmpr[BN_AB];
    }  
  }
  else if (complex_flag==1){

    for (BN_AB=0; BN_AB<My_NumGridB_AB; BN_AB++){
      ReVr[BN_AB] = ReTmpr[BN_AB];
      ImVr[BN_AB] = ImTmpr[BN_AB];
    }  
  }

  /* freeing of arrays */

  free(ReTmpr);
  free(ImTmpr);
}



