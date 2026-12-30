/* Independent Fourier sums on small distributed grids. The test constructs
   its own coordinate maps and calls the production transforms. */
#include <math.h>
#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../source/openmx_common.h"
#include "../source/fft_lines.h"
#include "../source/tran_prototypes.h"

enum { TestRanks=4, TestPoints=60 };
typedef enum { RealAB, MiddleCA, ReciprocalCB } Layout;
typedef struct {
  int count[TestRanks], ids[TestRanks], offset[TestRanks+1], peers, maximum;
  int storage[TestRanks][TestPoints], *indices[TestRanks];
} IndexTable;
static int here, ranks, sizes[3], volume, checks;
static int axes[][3] = {{0,1,2}, {2,0,1}, {2,1,0}};
static double worst;
static const double guard = -0x1.4321a8p+60;

static void require_test(int ok, const char *what, int detail)
{
  if (ok) return;
  fprintf(stderr,"FFT check failed on rank %d, grid %d x %d x %d, %s (%d)\n",
          here,sizes[0],sizes[1],sizes[2],what,detail);
  MPI_Abort(mpi_comm_level1,1);
  exit(1);
}

static int width(Layout order)
{
  return sizes[axes[order][2]];
}

static int begin_at(Layout order, int rank)
{
  int n = width(order);
  return ((volume/n*rank+ranks-1)/ranks)*n;
}

static int owner_of(Layout order, int i)
{
  int n = width(order);
  return (i/n)*ranks/(volume/n);
}

static int owned(Layout order)
{
  return begin_at(order,here+1)-begin_at(order,here);
}

static void decode(Layout order, int index, int pos[3])
{
  for (int i=2;i>=0;i--){
    int axis = axes[order][i];
    pos[axis] = index%sizes[axis];
    index /= sizes[axis];
  }
}

/* Every rank enumerates source coordinates in global order. The sender
   and receiver independently append local indices in that same order. */
static void prepare_maps(Layout from, Layout to, IndexTable pair[2])
{
  memset(pair,0,2*sizeof(*pair));
  for (int i=0;i<volume;i++){
    int point[3],j=0;
    decode(from,i,point);
    for (int k=0;k<3;k++){
      int a = axes[to][k];
      j = j*sizes[a]+point[a];
    }
    int s=owner_of(from,i), d=owner_of(to,j);
    if (s==here) pair[0].storage[d][pair[0].count[d]++] = i-begin_at(from,here);
    if (d==here) pair[1].storage[s][pair[1].count[s]++] = j-begin_at(to,here);
  }
  for (int side=0;side<2;side++){
    IndexTable *p = pair+side;
    for (int t=0;t<ranks;t++){
      int peer = (here+(side?-t:t)+ranks)%ranks, n=p->count[peer];
      p->indices[peer] = p->storage[peer];
      if (!n) continue;
      p->ids[p->peers] = peer;
      p->offset[p->peers+1] = p->offset[p->peers]+n;
      p->peers++;
      if (n>p->maximum) p->maximum=n;
    }
    require_test(p->offset[p->peers]==owned(side?to:from),"map size",side);
  }
}

#define BIND_MAP(name,side,action,table) do {                        \
  NN_B_##name##_##side = (table).peers;                              \
  ID_NN_B_##name##_##side = (table).ids;                             \
  GP_B_##name##_##side = (table).offset;                             \
  Num_##action##_Grid_B_##name = (table).count;                     \
  Max_Num_##action##_Grid_B_##name = (table).maximum;               \
  Index_##action##_Grid_B_##name = (table).indices;                  \
} while (0)

static void set_mesh(const int mesh[3])
{
  static IndexTable a[2], b[2];
  memcpy(sizes,mesh,sizeof(sizes));
  Ngrid1=sizes[0]; Ngrid2=sizes[1]; Ngrid3=sizes[2];
  volume = Ngrid1*Ngrid2*Ngrid3;
  require_test(volume<=TestPoints,"volume",volume);
  List_YOUSO[17]=0;
  for (int i=0;i<3;i++) if (sizes[i]>List_YOUSO[17]) List_YOUSO[17]=sizes[i];
  My_NumGridB_AB=owned(RealAB);
  My_NumGridB_CA=owned(MiddleCA);
  My_NumGridB_CB=owned(ReciprocalCB);
  My_Max_NumGridB=My_NumGridB_AB;
  if (My_NumGridB_CA>My_Max_NumGridB) My_Max_NumGridB=My_NumGridB_CA;
  if (My_NumGridB_CB>My_Max_NumGridB) My_Max_NumGridB=My_NumGridB_CB;
  prepare_maps(RealAB,MiddleCA,a);
  prepare_maps(MiddleCA,ReciprocalCB,b);
  BIND_MAP(AB2CA,S,Snd,a[0]); BIND_MAP(AB2CA,R,Rcv,a[1]);
  BIND_MAP(CA2CB,S,Snd,b[0]); BIND_MAP(CA2CB,R,Rcv,b[1]);
}
#undef BIND_MAP

static dcomplex field(const int x[3])
{
  return (dcomplex){((3*x[0]+7*x[1]+11*x[2]+2) % 17-8)/8.0,
                    ((x[0]*x[2]+5*x[1]+2*x[2]+1) % 11-5)/4.0};
}

/* The planar transform leaves the first coordinate in real space.
   Both raw transforms here are unnormalized. */
static dcomplex direct_sum(const int y[3], int planar, int inverse)
{
  long double re=0,im=0;
  for (int i=0;i<volume;i++){
    int x[3];
    decode(RealAB,i,x);
    if (planar && x[0]!=y[0]) continue;
    long double phase=0;
    for (int j=planar;j<3;j++) phase+=(long double)x[j]*y[j]/sizes[j];
    phase *= (inverse?2:-2)*acosl(-1.0L);
    dcomplex z=field(x);
    re+=z.r*cosl(phase)-z.i*sinl(phase);
    im+=z.r*sinl(phase)+z.i*cosl(phase);
  }
  return (dcomplex){(double)re,(double)im};
}

enum CheckMode { Forward, RawInverse, ComplexOutput, RealNull, RealSame, RealUnused };
static void verify_plane(void)
{
  dcomplex elements[TestPoints], *plane[TestPoints];
  for(int j=0;j<Ngrid2;j++){
    plane[j]=elements+j*Ngrid3;
    for(int k=0;k<Ngrid3;k++){
      int x[]={0,j,k};
      plane[j][k]=field(x);
    }
  }
  Grid_FFT_Plane(plane,Ngrid2,Ngrid3);
  for(int j=0;j<Ngrid2;j++)
    for(int k=0;k<Ngrid3;k++){
      int y[]={0,j,k};
      dcomplex z=direct_sum(y,1,0);
      double scale=1.0/((double)Ngrid2*Ngrid3);
      double err=hypot(plane[j][k].r-z.r*scale,plane[j][k].i-z.i*scale);
      require_test(isfinite(err)&&err<=1.0e-10,"plane normalization",k);
      if(err>worst)worst=err;
    }
}

static void verify_transform(int planar, enum CheckMode mode, int shared)
{
  int inverse=mode!=Forward, raw=mode<=RawInverse, want_imag=mode<=ComplexOutput;
  Layout from=inverse?ReciprocalCB:RealAB, to=inverse?RealAB:ReciprocalCB;
  double a[4][TestPoints+2], saved[2][TestPoints+2];
  double *sr=a[0]+1, *si=a[1]+1, *dr=a[2]+1, *di=a[3]+1;
  for (int c=0;c<4;c++) for(int i=0;i<TestPoints+2;i++) a[c][i]=guard;
  for (int i=0;i<owned(from);i++){
    int x[3]; decode(from,begin_at(from,here)+i,x);
    dcomplex z=field(x);
    sr[i]=z.r; si[i]=z.i;
  }
  memcpy(saved,a,sizeof(saved));
  if (shared){dr=sr;di=si;}
  if (!inverse) (planar ? FFT2D_Poisson : FFT_Poisson)(sr,si,dr,di);
  else if (raw) Inverse_FFT_Poisson(dr,di,sr,si);
  else {
    double *out_imag = mode==RealSame ? dr : mode==RealNull ? NULL : di;
    (planar ? Get_Value_inReal2D : Get_Value_inReal)(want_imag,dr,out_imag,sr,si);
  }
  if (!shared && (!planar || inverse)) require_test(!memcmp(saved,a,sizeof(saved)),"input modified",mode);
  for (int c=0;c<4;c++){
    int allowed = c<2 || raw ? My_Max_NumGridB : c==3&&!want_imag ? 0 : owned(to);
    require_test(a[c][0]==guard,"leading guard",c);
    for (int i=allowed+1;i<TestPoints+2;i++) require_test(a[c][i]==guard,"trailing guard",c);
  }
  for (int i=0;i<owned(to);i++){
    int y[3]; decode(to,begin_at(to,here)+i,y);
    dcomplex z=direct_sum(y,planar,inverse);
    double err=hypot(dr[i]-z.r,want_imag ? di[i]-z.i : 0.0);
    require_test(isfinite(err)&&err<=1.0e-10,"direct sum",10*planar+mode);
    if (err>worst) worst=err;
    checks++;
  }
}

int main(int argc,char **argv)
{
  int world,provided;
  MPI_Init_thread(&argc,&argv,MPI_THREAD_FUNNELED,&provided);
  MPI_Comm_rank(MPI_COMM_WORLD,&world);
  MPI_Comm_split(MPI_COMM_WORLD,0,-world,&mpi_comm_level1);
  MPI_Comm_rank(mpi_comm_level1,&here);
  MPI_Comm_size(mpi_comm_level1,&ranks);
  MYID_MPI_COMM_WORLD=world; NUMPROCS_MPI_COMM_WORLD=ranks;
  require_test(provided>=MPI_THREAD_FUNNELED,"MPI thread support",provided);
  require_test(ranks==1||ranks==4,"ranks",ranks);
  const int grids[][3]={{3,5,4},{4,3,5},{2,1,3},{1,2,3},{1,1,1},{3,5,4}};
  int coverage[3]={0},expected=0;
  for (int j=0;j<(int)(sizeof(grids)/sizeof(grids[0]));j++){
    set_mesh(grids[j]);
    verify_plane();
    coverage[0]|=My_NumGridB_CA>My_NumGridB_AB;
    coverage[1]|=!My_NumGridB_AB && My_NumGridB_CA>0;
    coverage[2]|=My_Max_NumGridB==0;
    for(int planar=0;planar<2;planar++)
      for(int mode=Forward;mode<=RealUnused;mode++)
        if(!planar || mode!=RawInverse) verify_transform(planar,(enum CheckMode)mode,0);
    for(int planar=0;planar<2;planar++){
      verify_transform(planar,Forward,1);
      verify_transform(planar,ComplexOutput,1);
      verify_transform(planar,RealSame,1);
    }
    expected+=17*volume;
    if(j==2) Free_Grid_FFT();
  }
  Free_Grid_FFT();
  MPI_Allreduce(MPI_IN_PLACE,coverage,3,MPI_INT,MPI_MAX,mpi_comm_level1);
  MPI_Allreduce(MPI_IN_PLACE,&worst,1,MPI_DOUBLE,MPI_MAX,mpi_comm_level1);
  MPI_Allreduce(MPI_IN_PLACE,&checks,1,MPI_INT,MPI_SUM,mpi_comm_level1);
  require_test(checks==expected,"output count",checks);
  if (ranks==4) for(int i=0;i<3;i++) require_test(coverage[i],"missing edge case",i);
  if (!here) printf("FFT checks on %d MPI processes, %d points, maximum error %.6g, boundary cases %d/%d/%d\n",
                    ranks,checks,worst,coverage[0],coverage[1],coverage[2]);
  MPI_Comm_free(&mpi_comm_level1);
  MPI_Finalize();
  return 0;
}
