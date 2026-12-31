/**********************************************************************
  Set_Density_Grid.c:

     Set_Density_Grid.c is a subroutine to calculate a charge density 
     on grid by one-particle wave functions.

  Log of Set_Density_Grid.c:

     22/Nov/2001  Released by T. Ozaki
     19/Apr/2013  Modified by A.M. Ito     

***********************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <math.h>
#include "openmx_common.h"
#include "mpi.h"
#include <omp.h>
#include "force_density.h"
#include "cpu_dispatch.h"
#include "grid_orbitals.h"
#include "grid_device.h"
#include "atom_grid.h"
#include "grid_transfer.h"

#define  measure_time   0

/* Points of one atom that a thread contracts with all neighbors at once. */
enum { DensityTile = 512 };

/* Move a tile boundary behind the last periodic image of its grid point,
   because the overlap lists keep only the order of the grid points. */
static int tile_boundary(int atom, int tile, int points)
{
  if (tile==0) return 0;
  int p = tile<(points-1)/DensityTile+1 ? tile*DensityTile : points;
  while (p<points && GridListAtom[atom][p]==GridListAtom[atom][p-1]) p++;
  return p;
}

/* First overlap whose point of the central atom is not below the bound. */
static int first_overlap(const int *center, int first, int last, int bound)
{
  while (first<last){
    int middle = first+(last-first)/2;
    if (center[middle]<bound) first = middle+1;
    else last = middle;
  }
  return first;
}

/* Add the density of one block of overlap points of a pair. */
OPENMX_AVX2
static void add_density(GridOrbitals left, GridOrbitals right, int channels,
                        int first, int count, double *matrix, double *work, double **density)
{
  const int rows = left.count, width = channels*rows;
  double *product = work+(size_t)count*rows, *packed = product+(size_t)count*width;
  multiply_orbitals(product, matrix, width, right, first, count, packed);
  pack_orbitals(work, left, first, count);
  for (int q=0; q<count; q++){
    const double *orbital = work+(size_t)q*rows;
    for (int s=0; s<channels; s++){
      const double *column = product+(size_t)q*width+s*rows;
      double sum = 0.0;
#pragma omp simd reduction(+:sum)
      for (int i=0; i<rows; i++) sum += orbital[i]*column[i];
      density[s][left.indices[first+q]] += sum;
    }
  }
}

static void atom_grid_error(void)
{
  fprintf(stderr, "Cannot allocate or map the atom grid.\n");
  MPI_Abort(mpi_comm_level1, EXIT_FAILURE);
  exit(EXIT_FAILURE);
}

void atom_grid_init(AtomGrid *grid, int fields, char *memory_label)
{
  int rank;
  MPI_Comm_rank(mpi_comm_level1, &rank);
  MPI_Comm_size(mpi_comm_level1, &grid->ranks);
  if (fields<1 || fields>4) atom_grid_error();
  grid->fields = fields;
  size_t points = 0;
  for (int a=1; a<=Matomnum; a++) points += GridN_Atom[M2G[a]];
  if (points>SIZE_MAX/sizeof(double)/fields) atom_grid_error();
  grid->data = malloc(sizeof(double)*fields*(points ? points : 1));
  if (!grid->data) atom_grid_error();
  for (int c=0; c<fields; c++){
    double **rows = malloc(sizeof(*rows)*(Matomnum+1));
    if (!rows) atom_grid_error();
    grid->atom[c] = rows;
    rows[0] = NULL;
    size_t offset = c*points;
    for (int a=1; a<=Matomnum; a++){
      rows[a] = grid->data+offset;
      offset += GridN_Atom[M2G[a]];
    }
  }

  /* On one rank the layout already matches Index_Rcv_Grid_A2B. */
  grid->received = NULL;
  if (grid->ranks==1){
    if (points!=(size_t)Num_Rcv_Grid_A2B[0]) atom_grid_error();
    grid->received = &grid->data;
  }
  if (memory_label){
    size_t entries = points;
    if (grid->ranks>1){
      for (int r=0; r<grid->ranks; r++){
        entries += Num_Snd_Grid_A2B[r];
        if (r!=rank) entries += Num_Rcv_Grid_A2B[r];
      }
    }
    PrintMemory(memory_label, sizeof(double)*fields*entries, NULL);
  }
}

void atom_grid_exchange(AtomGrid *grid)
{
  const int ranks = grid->ranks, fields = grid->fields;
  if (ranks==1) return;

  int rank;
  MPI_Comm_rank(mpi_comm_level1, &rank);
  double **send = malloc(sizeof(*send)*ranks);
  grid->received = malloc(sizeof(*grid->received)*ranks);
  int *offset = calloc(ranks, sizeof(*offset));
  int capacity = NN_A2B_S+NN_A2B_R;
  MPI_Request *requests = malloc(sizeof(*requests)*capacity);
  if (!send || !grid->received || !offset || (capacity && !requests)) atom_grid_error();

  int pending = 0;
  for (int r=0; r<ranks; r++){
    int ns = Num_Snd_Grid_A2B[r], nr = Num_Rcv_Grid_A2B[r];
    if (ns<0 || nr<0 || ns>INT_MAX/fields || nr>INT_MAX/fields) atom_grid_error();
    send[r] = malloc(sizeof(double)*fields*ns);
    if (ns && !send[r]) atom_grid_error();
    if (r==rank){
      if (ns!=nr) atom_grid_error();
      grid->received[r] = send[r];
      continue;
    }
    grid->received[r] = malloc(sizeof(double)*fields*nr);
    if (nr){
      if (!grid->received[r]) atom_grid_error();
      MPI_Irecv(grid->received[r], fields*nr, MPI_DOUBLE, r, 999, mpi_comm_level1,
                &requests[pending++]);
    }
  }

  /* Partition B distributes whole lines along the third grid axis. */
  const unsigned long long lines = (unsigned long long)Ngrid1*Ngrid2;
  for (int a=1; a<=Matomnum; a++){
    for (int p=0; p<GridN_Atom[M2G[a]]; p++){
      unsigned long long line = GridListAtom[a][p]/Ngrid3;
      int r = line*ranks/lines;
      if (r<0 || r>=ranks || offset[r]>=Num_Snd_Grid_A2B[r]) atom_grid_error();
      int pos = offset[r]++;
      for (int c=0; c<fields; c++)
        send[r][c*Num_Snd_Grid_A2B[r]+pos] = grid->atom[c][a][p];
    }
  }

  for (int r=0; r<ranks; r++){
    if (offset[r]!=Num_Snd_Grid_A2B[r]) atom_grid_error();
    if (r!=rank && offset[r])
      MPI_Isend(send[r], fields*offset[r], MPI_DOUBLE, r, 999, mpi_comm_level1,
                &requests[pending++]);
  }
  if (pending) MPI_Waitall(pending, requests, MPI_STATUSES_IGNORE);
  for (int r=0; r<ranks; r++) if (r!=rank) free(send[r]);
  free(requests);
  free(offset);
  free(send);
}

void atom_grid_sum(AtomGrid *grid, double **target, int all_images)
{
  atom_grid_exchange(grid);
  for (int c=0; c<grid->fields; c++)
    for (int b=0; b<My_NumGridB_AB; b++) target[c][b] = 0.0;
  for (int r=0; r<grid->ranks; r++){
    const size_t n = Num_Rcv_Grid_A2B[r];
    const int *index = Index_Rcv_Grid_A2B[r];
    for (size_t p=0; p<n; p++){
      if (!all_images && !density_image(index[3*p+2])) continue;
      for (int c=0; c<grid->fields; c++)
        target[c][index[3*p]] += grid->received[r][c*n+p];
    }
  }
}

void atom_grid_free(AtomGrid *grid)
{
  if (grid->ranks>1 && grid->received){
    for (int r=0; r<grid->ranks; r++) free(grid->received[r]);
    free(grid->received);
  }
  for (int c=0; c<grid->fields; c++) free(grid->atom[c]);
  free(grid->data);
}

/* Each tile of points belongs to one thread, so neither the number of
   threads nor the schedule changes the order of the additions. */
void atom_grid_density(AtomGrid *grid, int contracted, double *****cdm)
{
  const int channels = grid->fields;
#ifdef OPENMX_CUDA_GRID
  if (channels==SpinP_switch+1 && grid_device_density(cdm,grid->data)) return;
#endif
  const size_t size = List_YOUSO[7], stride = channels*size*size;
  int visits, largest = 0, *start = Force_Buffer((size_t)Matomnum+2, sizeof(*start), 1);
  int rank;
  MPI_Comm_rank(mpi_comm_level1, &rank);
  GridPair *pairs = grid_pairs(rank, &visits);
  for (int v=0; v<visits; v++) start[pairs[v].atom+1]++;
  for (int atom=1; atom<=Matomnum; atom++){
    if (largest<start[atom+1]) largest = start[atom+1];
    start[atom+1] += start[atom];
  }
  double *matrix = grid_workspace(largest*stride);

#pragma omp parallel
  {
    double *work = grid_workspace(2*size+channels*size);
    for (int atom=1; atom<=Matomnum; atom++){
      const int global = M2G[atom], points = GridN_Atom[global], own = start[atom+1]-start[atom];
      const int rows = Spe_Total_CNO[WhatSpecies[global]], width = channels*rows;
      const GridPair *pair = pairs+start[atom];
      double before, after;
#pragma omp master
      dtime(&before);

      /* The central orbitals of all channels follow each neighbor orbital.
         A visit for both blocks contracts the sum with the reverse block. */
#pragma omp for
      for (int v=0; v<own; v++){
        const int h = pair[v].h, other = pair[v].other;
        const int cols = Spe_Total_CNO[WhatSpecies[natn[global][h]]];
        for (int s=0; s<channels; s++){
          double **reverse = other ? cdm[s][other][pair[v].reverse] : NULL;
          for (int i=0; i<rows; i++)
            for (int j=0; j<cols; j++)
              matrix[v*stride+j*width+s*rows+i] = cdm[s][atom][h][i][j] + (reverse ? reverse[j][i] : 0.0);
        }
      }

#pragma omp for schedule(dynamic)
      for (int tile=0; tile<(points+DensityTile-1)/DensityTile; tile++){
        const int begin = tile_boundary(atom, tile, points);
        const int end = tile_boundary(atom, tile+1, points);
        double *density[4];
        for (int s=0; s<channels; s++){
          density[s] = grid->atom[s][atom];
          for (int p=begin; p<end; p++) density[s][p] = 0.0;
        }
        for (int v=0; v<own; v++){
          const int h = pair[v].h, cols = Spe_Total_CNO[WhatSpecies[natn[global][h]]];
          const int block = grid_block_points(rows+width+cols), overlaps = NumOLG[atom][h];
          GridOrbitals left = grid_center(atom, h, contracted, rows);
          GridOrbitals right = grid_neighbor(rank, atom, h, contracted, cols);
          int first = first_overlap(left.indices, 0, overlaps, begin);
          int last = first_overlap(left.indices, first,
                                   first+grid_block_size(first, overlaps, end-begin), end);
          for (; first<last; first+=block)
            add_density(left, right, channels, first, grid_block_size(first, last, block),
                        matrix+v*stride, work, density);
        }
      }

#pragma omp master
      {
        dtime(&after);
        time_per_atom[global] += after-before;
      }
    }
    free(work);
  }
  free(matrix);
  free(pairs);
  free(start);
}

double Set_Density_Grid(int Cnt_kind, int Calc_CntOrbital_ON, double *****CDM, double **Density_Grid_B0)
{
  static int firsttime=1;
  int al,L0,Mul0,M0,p,size1,size2;
  int Gc_AN,Mc_AN,BN,Nc;
  int Cwan,NO0,i,j,k,n;
  int Max_Size,My_Max;
  double tmp0;
  double TStime,TEtime;
  double *tmp_array;
  double *tmp_array2;
  int *Snd_Size,*Rcv_Size;
  int numprocs,myid,tag=999,ID,IDS,IDR;
  double Stime_atom, Etime_atom;
  double time0,time1,time2;

  MPI_Status stat;
  MPI_Request request;

  /* MPI */
  MPI_Comm_size(mpi_comm_level1,&numprocs);
  MPI_Comm_rank(mpi_comm_level1,&myid);
  
  dtime(&TStime);

  AtomGrid grid;
  atom_grid_init(&grid, SpinP_switch+1, firsttime ? "Set_Density_Grid: atom grids and A2B" : NULL);
  firsttime = 0;

  /****************************************************
                when orbital optimization
  ****************************************************/

  if (Calc_CntOrbital_ON==1 && Cnt_kind==0 && Cnt_switch==1){
      
    for (Mc_AN=1; Mc_AN<=Matomnum; Mc_AN++){
       
      dtime(&Stime_atom);
      
      /* COrbs_Grid */
 
      Gc_AN = M2G[Mc_AN];
      Cwan = WhatSpecies[Gc_AN];
      for (Nc=0; Nc<GridN_Atom[Gc_AN]; Nc++){

        al = -1;
	for (L0=0; L0<=Spe_MaxL_Basis[Cwan]; L0++){
	  for (Mul0=0; Mul0<Spe_Num_CBasis[Cwan][L0]; Mul0++){
	    for (M0=0; M0<=2*L0; M0++){

	      al++;
	      tmp0 = 0.0;

	      for (p=0; p<Spe_Specified_Num[Cwan][al]; p++){
	        j = Spe_Trans_Orbital[Cwan][al][p];  
	        tmp0 += CntCoes[Mc_AN][al][p]*Orbs_Grid[Mc_AN][Nc][j];/* AITUNE */
	      }

	      COrbs_Grid[Mc_AN][al][Nc] = (Type_Orbs_Grid)tmp0;
	    }
	  }
        }
      }

      dtime(&Etime_atom);
      time_per_atom[Gc_AN] += Etime_atom - Stime_atom;
    }

    /**********************************************
     MPI:

     COrbs_Grid    
    ***********************************************/

    /* allocation of arrays  */
    Snd_Size = (int*)malloc(sizeof(int)*numprocs); 
    Rcv_Size = (int*)malloc(sizeof(int)*numprocs); 

    /* find data size for sending and receiving */

    My_Max = -10000;
    for (ID=0; ID<numprocs; ID++){

      IDS = (myid + ID) % numprocs;
      IDR = (myid - ID + numprocs) % numprocs;

      if (ID!=0){
        /*  sending size */
        if (F_Snd_Num[IDS]!=0){
          /* find data size */ 
          size1 = 0; 
          for (n=0; n<F_Snd_Num[IDS]; n++){
            Gc_AN = Snd_GAN[IDS][n];
            Cwan = WhatSpecies[Gc_AN];
            size1 += GridN_Atom[Gc_AN]*Spe_Total_CNO[Cwan];
          }

          Snd_Size[IDS] = size1;
          MPI_Isend(&size1, 1, MPI_INT, IDS, tag, mpi_comm_level1, &request);
        }
        else{
          Snd_Size[IDS] = 0;
        }

        /* receiving size */
        if (F_Rcv_Num[IDR]!=0){
          MPI_Recv(&size2, 1, MPI_INT, IDR, tag, mpi_comm_level1, &stat);
          Rcv_Size[IDR] = size2;
        }
        else{
          Rcv_Size[IDR] = 0;
        }
        if (F_Snd_Num[IDS]!=0) MPI_Wait(&request,&stat);
      } 
      else{
        Snd_Size[IDS] = 0;
        Rcv_Size[IDR] = 0;
      }

      if (My_Max<Snd_Size[IDS]) My_Max = Snd_Size[IDS];
      if (My_Max<Rcv_Size[IDR]) My_Max = Rcv_Size[IDR];

    }  

    MPI_Allreduce(&My_Max, &Max_Size, 1, MPI_INT, MPI_MAX, mpi_comm_level1);
    /* allocation of arrays */ 
    tmp_array  = (double*)malloc(sizeof(double)*Max_Size);
    tmp_array2 = (double*)malloc(sizeof(double)*Max_Size);

    /* send and receive COrbs_Grid */

    for (ID=0; ID<numprocs; ID++){

      IDS = (myid + ID) % numprocs;
      IDR = (myid - ID + numprocs) % numprocs;

      if (ID!=0){

        /* sending of data */ 

        if (F_Snd_Num[IDS]!=0){

          /* find data size */
          size1 = Snd_Size[IDS];

          /* multidimentional array to vector array */
          k = 0; 
          for (n=0; n<F_Snd_Num[IDS]; n++){
            Mc_AN = Snd_MAN[IDS][n];
            Gc_AN = Snd_GAN[IDS][n];
            Cwan = WhatSpecies[Gc_AN];
            NO0 = Spe_Total_CNO[Cwan]; 
            for (i=0; i<NO0; i++){
              for (Nc=0; Nc<GridN_Atom[Gc_AN]; Nc++){
                tmp_array[k] = COrbs_Grid[Mc_AN][i][Nc];
                k++;
              }          
            }
          } 

          /* MPI_Isend */
          MPI_Isend(&tmp_array[0], size1, MPI_DOUBLE, IDS,
                    tag, mpi_comm_level1, &request);
        }

        /* receiving of block data */

        if (F_Rcv_Num[IDR]!=0){

          /* find data size */
          size2 = Rcv_Size[IDR]; 

          /* MPI_Recv */
          MPI_Recv(&tmp_array2[0], size2, MPI_DOUBLE, IDR, tag, mpi_comm_level1, &stat);

          k = 0;
          Mc_AN = F_TopMAN[IDR] - 1;
          for (n=0; n<F_Rcv_Num[IDR]; n++){
            Mc_AN++;
            Gc_AN = Rcv_GAN[IDR][n];
            Cwan = WhatSpecies[Gc_AN];
            NO0 = Spe_Total_CNO[Cwan]; 

            for (i=0; i<NO0; i++){
              for (Nc=0; Nc<GridN_Atom[Gc_AN]; Nc++){
                COrbs_Grid[Mc_AN][i][Nc] = tmp_array2[k];
                k++;
              }          
            }
          }
        }
        if (F_Snd_Num[IDS]!=0) MPI_Wait(&request,&stat);
      } 
    }  

    /* freeing of arrays  */
    free(tmp_array);
    free(tmp_array2);
    free(Snd_Size);
    free(Rcv_Size);
  }

  /**********************************************
              calculate Tmp_Den_Grid
  ***********************************************/
    
  dtime(&time1);

  atom_grid_density(&grid, Cnt_kind==0 && Cnt_switch==1, CDM);

  dtime(&time2);
  if(myid==0 && measure_time){
    printf("Time for Part1=%18.5f\n",(time2-time1));fflush(stdout);
  }

  atom_grid_sum(&grid, Density_Grid_B0, 0);
  atom_grid_free(&grid);

  /****************************************************
   Conjugate complex of Density_Grid[3][MN] due to
   difference in the definition between density matrix
   and charge density
  ****************************************************/

  if (SpinP_switch==3){

    for (BN=0; BN<My_NumGridB_AB; BN++){
      Density_Grid_B0[3][BN] = -Density_Grid_B0[3][BN]; 
    }
  }

  /******************************************************
             MPI: from the partitions B to D
  ******************************************************/

  Density_Grid_Copy_B2D(Density_Grid_B0);


  /* elapsed time */
  dtime(&TEtime);
  time0 = TEtime - TStime;
  if(myid==0 && measure_time) printf("time0=%18.5f\n",time0);

  return time0;
}

static GridMap grid_to_c(void)
{
  return (GridMap){
    {NN_B2C_S,ID_NN_B2C_S,Num_Snd_Grid_B2C,GP_B2C_S,Index_Snd_Grid_B2C},
    {NN_B2C_R,ID_NN_B2C_R,Num_Rcv_Grid_B2C,GP_B2C_R,Index_Rcv_Grid_B2C},
    My_NumGridC
  };
}

static GridMap grid_to_d(void)
{
  return (GridMap){
    {NN_B2D_S,ID_NN_B2D_S,Num_Snd_Grid_B2D,GP_B2D_S,Index_Snd_Grid_B2D},
    {NN_B2D_R,ID_NN_B2D_R,Num_Rcv_Grid_B2D,GP_B2D_R,Index_Rcv_Grid_B2D},
    My_NumGridD
  };
}

#define GRID_MEMORY(origin,partition) {origin ": Work_Array_Snd_Grid_B2" #partition, \
                                       origin ": Work_Array_Rcv_Grid_B2" #partition,0,0}

static size_t remote_entries(GridRoute route, int local, int fields)
{
  int total = route.offsets[route.peers];
  if (total<local || (size_t)(total-local)>SIZE_MAX/sizeof(double)/fields) atom_grid_error();
  return (size_t)(total-local)*fields;
}

void Grid_Transfer(GridMap map, int fields, double *const *source,
                            double *const *target, GridMemory *memory)
{
  int rank;
  MPI_Comm_rank(mpi_comm_level1,&rank);
  GridRoute send = map.send, receive = map.receive;
  int local = send.counts[rank];
  if (fields<1 || local<0 || local!=receive.counts[rank]) atom_grid_error();
  size_t ns = remote_entries(send,local,fields);
  size_t nr = remote_entries(receive,local,fields);
  size_t capacity = (size_t)send.peers+receive.peers;
  if (local) capacity -= 2;
  if (nr>SIZE_MAX/sizeof(double)-ns || capacity>INT_MAX || capacity>SIZE_MAX/sizeof(MPI_Request)) atom_grid_error();

  double *out = ns ? malloc(ns*sizeof(*out)) : NULL;
  double *in = nr ? malloc(nr*sizeof(*in)) : NULL;
  MPI_Request *requests = capacity ? malloc(capacity*sizeof(*requests)) : NULL;
  if ((ns && !out) || (nr && !in) || (capacity && !requests)) atom_grid_error();
  size_t bytes = (ns+nr)*sizeof(double);
  if (bytes>memory->bytes) memory->bytes = bytes;
  if (capacity*sizeof(*requests)>memory->requests) memory->requests = capacity*sizeof(*requests);
  if (memory->send){
    PrintMemory(memory->send,ns*sizeof(*out),NULL);
    PrintMemory(memory->receive,nr*sizeof(*in),NULL);
    memory->send = NULL;
  }

  /* Post receives before packing sends. Keep the components of each
     transmitted point together and omit the local segment on both sides. */
  int pending = 0;
  for (int sending=0; sending<=1; sending++){
    GridRoute route = sending ? send : receive;
    size_t entries = sending ? ns : nr, used = 0;
    for (int i=0; i<route.peers; i++){
      int peer = route.ids[i];
      if (peer==rank) continue;
      int count = route.counts[peer];
      if (count<=0 || count>INT_MAX/fields || (size_t)count*fields>entries-used ||
          (size_t)pending>=capacity) atom_grid_error();
      double *buffer = (sending ? out : in)+used;
      MPI_Request *request = &requests[pending++];
      if (sending){
        const int *from = route.indices[peer];
        for (int p=0; p<count; p++)
          for (int c=0; c<fields; c++) buffer[p*fields+c] = source[c][from[p]];
        MPI_Isend(buffer,count*fields,MPI_DOUBLE,peer,999,mpi_comm_level1,request);
      }
      else MPI_Irecv(buffer,count*fields,MPI_DOUBLE,peer,999,mpi_comm_level1,request);
      used += (size_t)count*fields;
    }
    if (used!=entries) atom_grid_error();
  }

  /* The local maps are paired by position, independently of peer order.
     Copy directly while outstanding messages use their own storage. */
  if (local){
    const int *from = send.indices[rank], *to = receive.indices[rank];
#pragma omp parallel for schedule(static)
    for (int p=0; p<local; p++)
      for (int c=0; c<fields; c++) target[c][to[p]] = source[c][from[p]];
  }
  if (pending) MPI_Waitall(pending,requests,MPI_STATUSES_IGNORE);
  free(requests);
  free(out);

  size_t offset = 0;
  for (int i=0; i<receive.peers; i++){
    int peer = receive.ids[i];
    if (peer==rank) continue;
    const int *to = receive.indices[peer];
    for (int p=0; p<receive.counts[peer]; p++)
      for (int c=0; c<fields; c++) target[c][to[p]] = in[offset++];
  }
  free(in);
}

static void distribute_spin(GridMap map, double **source, double **target, GridMemory *memory)
{
  Grid_Transfer(map,SpinP_switch+1,source,target,memory);
  if (SpinP_switch==0){
    if (My_NumGridB_AB) memcpy(source[1],source[0],sizeof(double)*My_NumGridB_AB);
    if (map.points) memcpy(target[1],target[0],sizeof(double)*map.points);
  }
}

void Data_Grid_Copy_B2C_2(double **data_B, double **data_C)
{
  static GridMemory memory = GRID_MEMORY("Data_Grid_Copy_B2C_2",C);
  distribute_spin(grid_to_c(),data_B,data_C,&memory);
}

void Data_Grid_Copy_B2C_1(double *data_B, double *data_C)
{
  static GridMemory memory = GRID_MEMORY("Data_Grid_Copy_B2C_1",C);
  Grid_Transfer(grid_to_c(),1,&data_B,&data_C,&memory);
}

void Density_Grid_Copy_B2D(double **density)
{
  static GridMemory memory = GRID_MEMORY("Set_Density_Grid",D);
  distribute_spin(grid_to_d(),density,Density_Grid_D,&memory);
}

void atom_grid_distribute_density(void)
{
  static GridMemory c_memory = GRID_MEMORY("Set_Aden_Grid",C);
  static GridMemory d_memory = GRID_MEMORY("Set_Aden_Grid",D);
  /* Atomic superposition supplies both spin densities even for a
     nonmagnetic system. Partition D also needs both core densities. */
  int spins = SpinP_switch==3 ? 4 : 2;
  Grid_Transfer(grid_to_c(),spins,Density_Grid_B,Density_Grid,&c_memory);
  double *source[6], *target[6];
  for (int c=0; c<spins; c++){
    source[c] = Density_Grid_B[c];
    target[c] = Density_Grid_D[c];
  }
  for (int c=0; c<2; c++){
    source[spins+c] = PCCDensity_Grid_B[c];
    target[spins+c] = PCCDensity_Grid_D[c];
  }
  Grid_Transfer(grid_to_d(),spins+2,source,target,&d_memory);
}

#undef GRID_MEMORY

void diagonalize_nc_density(double **Density_Grid_B0)
{
  int BN,DN,Mc_AN,Gc_AN,Nog,GRc;
  double Re11,Re22,Re12,Im12;
  double phi[2],theta[2],sit,cot,sip,cop;
  double d1,d2,d3,x,y,z,Cxyz[4];
  double Nup[2],Ndown[2];
  /* for OpenMP */
  int OMPID,Nthrds;

  /************************************
     Density_Grid in the partition B
  ************************************/

#pragma omp parallel shared(Density_Grid_B0,My_NumGridB_AB) private(OMPID,Nthrds,BN,Re11,Re22,Re12,Im12,Nup,Ndown,theta,phi) default(none)
  {

    /* get info. on OpenMP */ 

    OMPID = omp_get_thread_num();
    Nthrds = omp_get_num_threads();

    for (BN=OMPID; BN<My_NumGridB_AB; BN+=Nthrds){

      Re11 = Density_Grid_B0[0][BN];
      Re22 = Density_Grid_B0[1][BN];
      Re12 = Density_Grid_B0[2][BN];
      Im12 = Density_Grid_B0[3][BN];

      EulerAngle_Spin( 1, Re11, Re22, Re12, Im12, Re12, -Im12, Nup, Ndown, theta, phi );

      Density_Grid_B0[0][BN] = Nup[0];
      Density_Grid_B0[1][BN] = Ndown[0];
      Density_Grid_B0[2][BN] = theta[0];
      Density_Grid_B0[3][BN] = phi[0];
    }

#pragma omp flush(Density_Grid_B)

  } /* #pragma omp parallel */

  /************************************
     Density_Grid in the partition D
  ************************************/

#pragma omp parallel shared(Density_Grid_D,My_NumGridD) private(OMPID,Nthrds,DN,Re11,Re22,Re12,Im12,Nup,Ndown,theta,phi) default(none)
  {

    /* get info. on OpenMP */ 

    OMPID = omp_get_thread_num();
    Nthrds = omp_get_num_threads();

    for (DN=OMPID; DN<My_NumGridD; DN+=Nthrds){

      Re11 = Density_Grid_D[0][DN];
      Re22 = Density_Grid_D[1][DN];
      Re12 = Density_Grid_D[2][DN];
      Im12 = Density_Grid_D[3][DN];

      EulerAngle_Spin( 1, Re11, Re22, Re12, Im12, Re12, -Im12, Nup, Ndown, theta, phi );

      Density_Grid_D[0][DN] = Nup[0];
      Density_Grid_D[1][DN] = Ndown[0];
      Density_Grid_D[2][DN] = theta[0];
      Density_Grid_D[3][DN] = phi[0];
    }

#pragma omp flush(Density_Grid_D)

  } /* #pragma omp parallel */

}
