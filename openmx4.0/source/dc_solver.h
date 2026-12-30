#ifndef OPENMX_DC_SOLVER_H
#define OPENMX_DC_SOLVER_H

#include <stdint.h>
#include "order_n_cluster.h"
#include "force_density.h"
#include "openmx_profile.h"

/* Include after openmx_common.h and lapack_prototypes.h. */
enum { DC_ENERGY_WIDTH = 15 };

/* Measure disjoint worker intervals with the thread clock. The MPI
   clock and the process profile are used only outside the team. */
enum { DC_INTERVALS = PROFILE_DC_STORE - PROFILE_DC_BASIS + 1 };
typedef struct {
  double start, busy, part[DC_INTERVALS];
} DcTiming;

static inline void dc_interval(DcTiming *time, enum ProfileKernel stage)
{
  if (time){
    double end;
    dtime(&end);
    time->part[stage-PROFILE_DC_BASIS] += end-time->start;
    time->start = end;
  }
}

typedef struct {
  int n, core, first;
  double **x, *values;
  DcTiming *time;
} DcSpace;

static void dc_error(const char *message)
{
  fprintf(stderr,"Divide and conquer: %s\n",message);
  abort();
}

/* The eigensolvers use one-based row pointers. BLAS sees a contiguous
   matrix starting at (1,1), with one unused entry per row. */
#define DC_MATRIX(table, n) do {                                     \
  size_t pitch = (size_t)(n)+1;                                      \
  (table) = Force_Zeros(pitch,sizeof(*(table)));                       \
  (table)[0] = Force_Zeros(pitch,pitch*sizeof(**(table)));             \
  for (size_t row=1; row<pitch; row++)                                \
    (table)[row] = (table)[0]+row*pitch;                              \
} while (0)

static void dc_free_rows(void *rows, void *data)
{
  free(data);
  free(rows);
}

static double **dc_new_basis(int n)
{
  double **x;
  DC_MATRIX(x,n);
  return x;
}

static int dc_overlap_basis(double **x, double *e, int n, int rebuild)
{
  if (!rebuild){
    double index = x[0][0];
    if (!isfinite(index) || index<1 || index>n || index!=floor(index))
      dc_error("invalid cached overlap rank");
    return (int)index;
  }

  Eigen_lapack(x,e,n,n);
  int first = 1;
  for (int j=1; j<=n; j++){
    if (!isfinite(e[j]) || (j>1 && e[j]<e[j-1])) dc_error("invalid overlap spectrum");
    if (e[j]<=0 || e[j]<Threshold_OLP_Eigen){
      first = j+1;
      if (level_stdout>=3) printf("<DC>  Discarded overlap eigenvalue %d %*.12f\n",j,DC_ENERGY_WIDTH,e[j]);
    }
  }
  if (first>n) dc_error("no retained overlap eigenvectors");
  for (int j=1; j<=n; j++) e[j] = j<first ? 0.0 : 1.0/sqrt(e[j]);
  for (int i=1; i<=n; i++){
    for (int j=1; j<=n; j++) x[i][j] *= e[j];
  }
  x[0][0] = first;
  return first;
}

static DcSpace dc_space(int atom, int *offset, double ****overlap, double **cache, int rebuild)
{
  DcSpace s = {0};
  s.n = local_cluster_layout(atom,offset,&s.core);
  if (!s.core || s.n>(INT_MAX-2)/4) dc_error("invalid cluster size");
  s.x = cache ? cache : dc_new_basis(s.n);
  s.values = Force_Zeros(2*(size_t)s.n+1,sizeof(double));
  if (!cache || rebuild){
    int center = M2G[atom];
    local_cluster_matrix(atom,offset,FNAN[center]+SNAN[center],overlap,&s.x[1][1],s.n+1);
  }
  s.first = dc_overlap_basis(s.x,s.values,s.n,!cache || rebuild);
  return s;
}

static void dc_release(DcSpace s, double **cache)
{
  if (!cache) dc_free_rows(s.x,s.x[0]);
  free(s.values);
}

/* In row-major storage the two transposed products give (H X)^T
   and X^T H X. Restore only the rows consumed by the pole residues. */
static void dc_real_solve(DcSpace s, double **h, double **c)
{
  int n = s.n, r = n-s.first+1, ld = n+1;
  double one = 1.0, zero = 0.0;
  double *x = &s.x[1][s.first], *a = &h[1][1], *b = &c[1][1];
  F77_NAME(dgemm,DGEMM)("T","T",&n,&r,&n,&one,a,&ld,x,&ld,&zero,b,&ld);
  F77_NAME(dgemm,DGEMM)("T","T",&r,&r,&n,&one,b,&ld,x,&ld,&zero,a,&ld);
  dc_interval(s.time,PROFILE_DC_PROJECT);
  Eigen_lapack_d(h,s.values,r,r);
  dc_interval(s.time,PROFILE_DC_EIGENSOLVE);
  F77_NAME(dgemm,DGEMM)("N","N",&r,&s.core,&r,&one,a,&ld,x,&ld,&zero,b,&ld);
  dc_interval(s.time,PROFILE_DC_BACKTRANSFORM);
}

/* Each local atom keeps only the retained states and first-shell
   orbital pairs. The state dimension is contiguous for DOS integration. */
typedef struct {
  int core, rows, states;
  int *offset;
  size_t bytes;
  void *data;
} DcPoles;

static void dc_poles(DcPoles *p, DcSpace s, int atom, const int *offset, int spinor)
{
  int center = M2G[atom], fields = spinor ? 3 : SpinP_switch+1;
  p->states = (s.n-s.first+1)*(spinor ? 2 : 1);
  p->core = s.core;
  p->rows = band_orbitals(center);
  size_t width = spinor ? sizeof(dcomplex) : sizeof(double);
  size_t entries = (size_t)fields*p->rows;
  if (entries>SIZE_MAX/p->core || entries*p->core>SIZE_MAX/p->states)
    dc_error("invalid residue dimensions");
  entries *= (size_t)p->core*p->states;
  p->data = Force_Zeros(entries,width);
  p->bytes = entries*width;
  size_t shell = (size_t)FNAN[center]+1;
  p->offset = Force_Zeros(shell,sizeof(int));
  memcpy(p->offset,offset,shell*sizeof(int));
}

static inline size_t dc_index(const DcPoles *p, int field, int h, int i, int j)
{
  size_t row = (size_t)field*p->rows+i;
  return (row*p->core+p->offset[h]-1+j)*p->states;
}

static inline double *dc_real(const DcPoles *p, int spin, int h, int i, int j)
{
  return (double *)p->data+dc_index(p,spin,h,i,j);
}

static inline dcomplex *dc_spin(const DcPoles *p, int component, int h, int i, int j)
{
  return (dcomplex *)p->data+dc_index(p,component,h,i,j);
}

static void dc_free_poles(DcPoles *p, int report)
{
  size_t bytes = 0;
  for (int atom=1; atom<=Matomnum; atom++){
    bytes += p[atom].bytes;
    free(p[atom].data);
    free(p[atom].offset);
  }
  if (report) PrintMemory("Divide_Conquer: Residues",bytes,NULL);
  free(p);
}

static inline dcomplex dc_residue(dcomplex a, dcomplex b)
{
  return (dcomplex){a.r*b.r+a.i*b.i,a.r*b.i-a.i*b.r};
}

/* Each local eigenstate contributes only to the central atom and its
   first neighbors. Spinors store the two diagonal and one cross term. */
static void dc_store_poles(DcPoles *p, int atom, int spin, int n, double **real, dcomplex **z)
{
  BandDensityBlock block = {.index=atom-1};
  while (band_next_block(&block,M2G,atom)){
    int h = block.h;
    for (int i=0; i<block.rows; i++){
      for (int j=0; j<block.cols; j++){
        int u = i+1, v = p->offset[h]+j;
        if (z){
          dcomplex *aa = dc_spin(p,0,h,i,j), *bb = dc_spin(p,1,h,i,j);
          dcomplex *ab = dc_spin(p,2,h,i,j);
          for (int k=1; k<=p->states; k++){
            aa[k-1] = dc_residue(z[u][k],z[v][k]);
            bb[k-1] = dc_residue(z[u+n][k],z[v+n][k]);
            ab[k-1] = dc_residue(z[u][k],z[v+n][k]);
          }
        }
        else {
          double *row = dc_real(p,spin,h,i,j);
          for (int k=1; k<=p->states; k++) row[k-1] = real[u][k]*real[v][k];
        }
      }
    }
  }
}

static void dc_collinear(DcSpace s, int atom, int *offset, SpinBlocks hks,
                         double ***energy, DcPoles *residues)
{
  int r = residues->states, center = M2G[atom];
  int last = FNAN[center]+SNAN[center];
  double **h, **c;
  DC_MATRIX(h,s.n);
  DC_MATRIX(c,s.n);
  for (int spin=0; spin<=SpinP_switch; spin++){
    local_cluster_matrix(atom,offset,last,hks[spin],&h[1][1],s.n+1);
    dc_interval(s.time,PROFILE_DC_ASSEMBLE);
    dc_real_solve(s,h,c);
    memcpy(energy[spin][atom],s.values+1,sizeof(double)*r);
    dc_store_poles(residues,atom,spin,s.n,c,NULL);
    dc_interval(s.time,PROFILE_DC_STORE);
  }
  dc_free_rows(h,h[0]);
  dc_free_rows(c,c[0]);
}

/* Dot a real overlap vector into a contiguous complex row. All three
   transforms traverse their physical orbitals in ascending order. */
static inline dcomplex dc_spin_dot(int count, const double *x, const dcomplex *v)
{
  dcomplex z = {0.0,0.0};
  for (int k=0; k<count; k++){
    z.r += x[k]*v[k].r;
    z.i += x[k]*v[k].i;
  }
  return z;
}

/* The full basis groups spins in two blocks. The retained space
   interleaves them, including after spatial overlap modes are removed. */
static void dc_spinor_solve(DcSpace s, dcomplex **h, dcomplex **c)
{
  int n = s.n, r = n-s.first+1, full = 2*n, kept = 2*r;
  double *x = Force_Zeros(n,sizeof(*x));
  for (int pass=0; pass<2; pass++){
    dcomplex **src = pass ? c : h, **dst = pass ? h : c;
    for (int i=0; i<r; i++){
      for (int k=0; k<n; k++) x[k] = s.x[1+k][s.first+i];
      for (int spin=0; spin<2; spin++){
        int row = 2*i+1+spin;
        /* Store (H X)^T first. Both Hermitian drivers read only the
           lower triangle of X^T H X in the second pass. */
        int cols = pass ? row : full;
        for (int j=1; j<=cols; j++)
          dst[row][j] = dc_spin_dot(n,x,src[j]+1+spin*n);
      }
    }
  }
  free(x);
  dc_interval(s.time,PROFILE_DC_PROJECT);
  EigenBand_lapack(h,s.values,kept,kept,1);
  dc_interval(s.time,PROFILE_DC_EIGENSOLVE);
  dcomplex *v = Force_Zeros(r,sizeof(*v));
  for (int k=1; k<=kept; k++){
    for (int spin=0; spin<2; spin++){
      for (int j=0; j<r; j++) v[j] = h[2*j+1+spin][k];
      for (int i=1; i<=s.core; i++)
        c[i+spin*n][k] = dc_spin_dot(r,s.x[i]+s.first,v);
    }
  }
  free(v);
  dc_interval(s.time,PROFILE_DC_BACKTRANSFORM);
}

static int dc_imaginary(void)
{
  return SO_switch || Hub_U_switch || Constraint_NCS_switch ||
         Zeeman_NCS_switch || Zeeman_NCO_switch;
}

static void dc_noncollinear(DcSpace s, int atom, const int *offset, SpinBlocks hks,
                            SpinBlocks imaginary, double **energy, DcPoles *density)
{
  int center = M2G[atom], n = s.n, last = FNAN[center]+SNAN[center];
  int extra = dc_imaginary();
  dcomplex **h, **c;
  DC_MATRIX(h,2*n);
  DC_MATRIX(c,2*n);
  for (int a=0; a<=last; a++){
    int left = natn[center][a], local = S_G2M[left], rows = band_orbitals(left);
    for (int b=0; b<=last; b++){
      int pair = RMI1[atom][a][b];
      if (pair<0) continue;
      int cols = band_orbitals(natn[center][b]);
      for (int i=0; i<rows; i++){
        for (int j=0; j<cols; j++){
          int u = offset[a]+i, v = offset[b]+j;
          double re = hks[2][local][pair][i][j], im = hks[3][local][pair][i][j];
          h[u][v].r = hks[0][local][pair][i][j];
          h[n+u][n+v].r = hks[1][local][pair][i][j];
          if (extra){
            h[u][v].i = imaginary[0][local][pair][i][j];
            h[n+u][n+v].i = imaginary[1][local][pair][i][j];
            im += imaginary[2][local][pair][i][j];
          }
          h[u][n+v] = (dcomplex){re,im};
          h[n+v][u] = (dcomplex){re,-im};
        }
      }
    }
  }
  dc_interval(s.time,PROFILE_DC_ASSEMBLE);
  dc_spinor_solve(s,h,c);
  dc_free_rows(h,h[0]);
  memcpy(energy[atom],s.values+1,sizeof(double)*density->states);
  dc_store_poles(density,atom,0,s.n,NULL,c);
  dc_free_rows(c,c[0]);
}

typedef struct {
  int *count;
  double ***collinear;
  double **spinor;
  DcPoles *poles;
} DcSpectrum;

static void dc_clusters(SpinBlocks hks, SpinBlocks imaginary, double ****overlap,
                        double ***cache, int rebuild, DcSpectrum out)
{
  const int profile = OpenMX_ProfileEnabled();
  DcTiming longest = {0};
#pragma omp parallel if(cache!=NULL)
  {
    DcTiming worker = {0};
    int *offset = Force_Zeros(List_YOUSO[2],sizeof(*offset));
#pragma omp for schedule(static,1) nowait
    for (int atom=1; atom<=Matomnum; atom++){
      double start, end;
      dtime(&start);
      worker.start = start;
      double **saved = cache ? cache[atom] : NULL;
      DcSpace s = dc_space(atom,offset,overlap,saved,rebuild);
      s.time = profile ? &worker : NULL;
      dc_interval(s.time,PROFILE_DC_BASIS);
      out.count[atom] = s.n-s.first+1;
      DcPoles *p = out.poles+atom;
      dc_poles(p,s,atom,offset,out.spinor!=NULL);
      if (out.collinear) dc_collinear(s,atom,offset,hks,out.collinear,p);
      else dc_noncollinear(s,atom,offset,hks,imaginary,out.spinor,p);
      dc_release(s,saved);
      dtime(&end);
      time_per_atom[M2G[atom]] += end-start;
      if (profile){
        worker.part[PROFILE_DC_STORE-PROFILE_DC_BASIS] += end-worker.start;
        worker.busy += end-start;
      }
    }
    free(offset);
    if (profile){
#pragma omp critical(openmx_dc_timing)
      if (worker.busy>longest.busy) longest = worker;
    }
  }

  /* Keep one worker's complete breakdown for each local cluster pass.
     Independent maxima would combine overlapping intervals. */
  if (longest.busy>0.0)
    for (int i=0; i<DC_INTERVALS; i++)
      OpenMX_RecordDuration(PROFILE_DC_BASIS+i,longest.part[i]);
}

#undef DC_MATRIX
#endif
