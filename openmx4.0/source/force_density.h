#ifndef OPENMX_FORCE_DENSITY_H
#define OPENMX_FORCE_DENSITY_H

#include <omp.h>

/* The outgoing part of the buffer precedes the incoming one. */
void Exchange_Buffer(double *data, int send, int to, int recv, int from);

/* Force derivatives use the first shell. Local eigensolvers also need
   the buffer atoms whose received rows begin at S_TopMAN. */
enum AtomShell { FirstShell, SecondShell };
void Exchange_Atom_Matrix(double *****matrix, int channels, const int *orbitals,
                          enum AtomShell shell);
/* Add the contributions to received rows at the owner of each atom. */
void Collect_Atom_Matrix(double *****matrix, int channels, const int *orbitals,
                         enum AtomShell shell);

/* Share the owned rows and allocate zeroed rows for the first shell. */
double *****Add_Neighbor_Rows(double *****local, int channels, const int *orbitals,
                              const char *label);
void Free_Neighbor_Rows(double *****matrix, int channels);

/* Contracted density in the primitive basis, including received rows. */
double *****Primitive_Density(double *****density, int channels);
void Free_Primitive_Density(double *****matrix, int channels);

/* Half-open ranges use the actual team, even with dynamic teams. */
typedef struct {
  int id;
  size_t begin, end;
} ForceRange;

static inline ForceRange Force_Range(size_t count)
{
  int id = omp_get_thread_num(), team = omp_get_num_threads();
  return (ForceRange){id, id*count/team, (id+1)*count/team};
}

static inline int Next_Force_Atom(ForceRange *range, int *local, int *global,
                                  int *species, double *start)
{
  if (range->begin==range->end) return 0;
  if (start) dtime(start);
  *local = (int)++range->begin;
  *global = M2G[*local];
  *species = WhatSpecies[*global];
  return 1;
}

/* Use uninitialized storage for buffers overwritten in full and zeroed
   storage for accumulators. The allocator also runs on OpenMP workers. */
void *Force_Buffer(size_t count, size_t size, int clear);

static inline void *Force_Zeros(size_t count, size_t size)
{
  return Force_Buffer(count, size, 1);
}

/* Operands on cache lines keep the rounding of library products fixed. */
double *Aligned_Buffer(size_t count);

/* The first Cartesian component owns the storage for all three. */
void Force_Components(double **x, double **y, double **z);
void Report_Force_Term(const char *label, int rank, int atom, double x, double y, double z);

typedef double StressPart[9];

static inline StressPart *Thread_Stress(int capacity)
{
  return Force_Zeros(capacity, sizeof(StressPart));
}

void Sum_Thread_Stress(StressPart *parts, int capacity, double factor, double total[9]);

static inline void Add_Stress_Product(StressPart part, double scale,
                                     double x, double y, double z,
                                     double dx, double dy, double dz)
{
  const double position[] = {x, y, z};
  const double derivative[] = {scale*dx, scale*dy, scale*dz};
  for (int i=0; i<3; i++)
    for (int j=0; j<3; j++) part[3*i+j] += derivative[j]*position[i];
}

void Overlap_Derivatives(double *****overlap, double *****edm,
                         double *fx, double *fy, double *fz, StressPart *stress);

/* The zero neighbor is the central atom. */
static inline int Force_Neighbor(int g, int h, int *neighbor, int *species)
{
  if (h>FNAN[g]) return 0;
  *neighbor = natn[g][h];
  *species = WhatSpecies[*neighbor];
  return 1;
}

/* Complex matrix indexed by spin component, row and column. */
typedef dcomplex ***SpinOrbitalBlock;

/* Both orbital indices run over List_YOUSO[7]. The three axes of
   a gradient share a block owned by the first axis. */
double ***Real_Orbitals(size_t planes);
void Free_Real_Orbitals(double ***block);
void Allocate_Real_Gradient(double ****x, double ****y, double ****z);
SpinOrbitalBlock Spin_Orbitals(size_t planes);
SpinOrbitalBlock Pair_Transforms(size_t integrals, int rows, int cols);
void Free_Spin_Orbitals(SpinOrbitalBlock block);
void Allocate_Gradient(SpinOrbitalBlock *x, SpinOrbitalBlock *y, SpinOrbitalBlock *z);

/* Owned blocks are read through the caller's density matrices. Only
   the additional first-neighbor atoms need private matrix storage. */
typedef struct {
  double *****real;
  double *****imag;
} ForceDensity;

/* The triangular pair list contains one orientation of each off-site
   pair. The unpolarized density also carries a spin multiplicity. */
static inline double Pair_Multiplicity(int h, int q, int full)
{
  double factor = full || h==q ? 1.0 : 2.0;
  return SpinP_switch ? factor : 2.0*factor;
}

static inline double Spin_Trace(ForceDensity density, int a, int pair, int i, int j,
                                int spinor, double factor, dcomplex uu, dcomplex dd, dcomplex ud)
{
  double *****dm = density.real, *****imag = density.imag;
  double up = dm[0][a][pair][i][j];
  if (!SpinP_switch) return factor*up*uu.r;
  double down = dm[1][a][pair][i][j];
  if (!spinor) return factor*(up*uu.r+down*dd.r);
  return up*uu.r - imag[0][a][pair][i][j]*uu.i
       + down*dd.r - imag[1][a][pair][i][j]*dd.i
       + 2.0*dm[2][a][pair][i][j]*ud.r - 2.0*dm[3][a][pair][i][j]*ud.i;
}

static inline void Neighbor_Offset(int g, int h, double offset[3])
{
  int other = natn[g][h], cell = ncn[g][h];
  for (int d=1; d<=3; d++) offset[d-1] = Gxyz[g][d]-Gxyz[other][d]-atv[cell][d];
}

void Kinetic_Derivatives(double *****kinetic, double *****overlap, ForceDensity density,
                         StressPart *stress, int rank);
ForceDensity Prepare_Force_Density(double *****local, int constraint, int report);
void Free_Force_Density(ForceDensity density);
void Prepare_Reference_Grid(int derivative);
void Prepare_Force_Overlap(double *****kinetic, double *****overlap);

int Damping_Gradient(int global, int h, int q, double cutoff, double weight,
                     double distance[4], double slope[3]);

/* The radial derivative acts on one endpoint. The second endpoint
   uses the transposed matrix with the original spin convention. */
static inline void Add_Projector_Gradient(int atom, int h, int pair, int spins,
                                          int rows, int cols, double dx, double dy, double dz,
                                          dcomplex ***x, dcomplex ***y, dcomplex ***z,
                                          dcomplex *****stress, const double *offset)
{
  double slope[] = {dx, dy, dz};
  dcomplex ***gradient[] = {x, y, z};
  int complex_spin = SpinP_switch==3 && SO_switch==1;
  for (int s=0; s<spins; s++){
    for (int i=0; i<rows; i++){
      for (int j=0; j<cols; j++){
        int a = h ? j : i;
        int b = h ? i : j;
        double real = HNL[s][atom][pair][a][b];
        double imag = complex_spin ? iHNL[s][atom][pair][a][b] : 0.0;
        for (int axis=0; axis<3; axis++){
          dcomplex *v = &gradient[axis][s][i][j];
          v->r += real*slope[axis];
          if (complex_spin) v->i += imag*slope[axis];
          if (stress && !h){
            for (int d=0; d<3; d++){
              dcomplex *w = &stress[s][axis+1][d+1][i][j];
              w->r += real*slope[axis]*offset[d];
              if (complex_spin) w->i += imag*slope[axis]*offset[d];
            }
          }
        }
      }
    }
  }
}

#endif
