/* Exercise both grid partitions on a directed ring. A repeated source
   point reaches two distinct halo positions. */
#include <stdio.h>
#include "../source/openmx_common.h"
#include "../source/atom_grid.h"

enum { Points = 5, Fields = 6 };

static double value(int rank, int field, int point)
{
  return 100*rank + 10*field + point + 1;
}

static int check(int rank, int ranks, int local, int remote)
{
  int next=(rank+1)%ranks, prior=(rank+ranks-1)%ranks;
  int send[ranks], receive[ranks], *from[ranks], *to[ranks];
  int peers=0, src[]={4,1,4,0,3}, dst[]={2,1,0,3,4}, only[]={0,1};
  int senders[2], receivers[2], so[3]={0}, ro[3]={0};
  for (int i=0; i<ranks; i++) send[i]=receive[i]=0;
  if (local){
    send[rank]=receive[rank]=3;
    from[rank]=src;
    to[rank]=dst;
    senders[peers]=rank;
    receivers[remote]=rank;
    peers++;
  }
  if (remote){
    send[next]=receive[prior]=2;
    from[next]=src+3;
    to[prior]=local ? dst+3 : only;
    senders[peers++]=next;
    receivers[0]=prior;
  }
  for (int i=0; i<peers; i++){
    so[i+1]=so[i]+send[senders[i]];
    ro[i+1]=ro[i]+receive[receivers[i]];
  }
  My_NumGridB_AB=Points;
  My_NumGridC=My_NumGridD=ro[peers];
  NN_B2C_S=NN_B2D_S=NN_B2C_R=NN_B2D_R=peers;
  ID_NN_B2C_S=ID_NN_B2D_S=senders;
  ID_NN_B2C_R=ID_NN_B2D_R=receivers;
  Num_Snd_Grid_B2C=Num_Snd_Grid_B2D=send;
  Num_Rcv_Grid_B2C=Num_Rcv_Grid_B2D=receive;
  Index_Snd_Grid_B2C=Index_Snd_Grid_B2D=from;
  Index_Rcv_Grid_B2C=Index_Rcv_Grid_B2D=to;
  GP_B2C_S=GP_B2D_S=so;
  GP_B2C_R=GP_B2D_R=ro;
  int failed=0, spins=SpinP_switch==3 ? 4 : 2;
  double b[Fields][Points], c[Fields][Points], d[Fields][Points];
  double *in[Fields], *out[Fields], *halo[Fields];
  for (int f=0; f<Fields; f++){
    in[f]=b[f]; out[f]=c[f]; halo[f]=d[f];
  }
  Density_Grid_B=in; Density_Grid=out; Density_Grid_D=halo;
  PCCDensity_Grid_B=in+spins; PCCDensity_Grid_D=halo+spins;
  for (int mode=0; mode<3; mode++){
    for (int f=0; f<Fields; f++)
      for (int p=0; p<Points; p++){
        b[f][p]=value(rank,f,p);
        c[f][p]=d[f][p]=-1;
      }
    if (!mode) Data_Grid_Copy_B2C_1(in[0],out[0]);
    else if (mode==1){
      Data_Grid_Copy_B2C_2(in,out);
      if (!SpinP_switch)
        for (int p=0; p<Points; p++) failed |= b[1][p]!=b[0][p];
      Density_Grid_Copy_B2D(in);
    }
    else atom_grid_distribute_density();
    for (int f=0; f<Fields; f++){
      for (int i=0; i<Points; i++){
        int own=local && i<3;
        if (!own && (!remote || i<3)) continue;
        int pos=own ? dst[i] : i-3*(1-local);
        int field=mode==1 && !SpinP_switch && f==1 ? 0 : f;
        double v=value(own ? rank : prior,field,src[i]);
        if (c[f][pos]!=(f<(mode ? spins : 1) ? v : -1)) failed=1;
        if (d[f][pos]!=(mode && f<spins+2*(mode==2) ? v : -1)) failed=1;
      }
    }
  }
  return failed;
}

int main(int argc, char **argv)
{
  int rank, ranks, failed=0;
  MPI_Init(&argc,&argv);
  mpi_comm_level1=MPI_COMM_WORLD;
  MPI_Comm_rank(mpi_comm_level1,&rank);
  MPI_Comm_size(mpi_comm_level1,&ranks);
  int modes[]={0,1,3};
  for (int m=0; m<3; m++){
    SpinP_switch=modes[m];
    for (int local=0; local<=1; local++)
      for (int remote=0; remote<=(ranks>1); remote++)
        failed |= check(rank,ranks,local,remote);
  }
  MPI_Allreduce(MPI_IN_PLACE,&failed,1,MPI_INT,MPI_MAX,mpi_comm_level1);
  if (!rank && !failed) printf("Grid exchange checks passed on %d ranks\n",ranks);
  MPI_Finalize();
  return failed;
}
