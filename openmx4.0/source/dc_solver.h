#ifndef OPENMX_DC_SOLVER_H
#define OPENMX_DC_SOLVER_H

#include <stdint.h>
#include "order_n_cluster.h"
#include "force_density.h"

/* Include after openmx_common.h and lapack_prototypes.h. */
enum { DC_ENERGY_WIDTH = 15 };

typedef struct {
  int n, core, first;
  double **x, *values;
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
  Eigen_lapack_d(h,s.values,r,r);
  F77_NAME(dgemm,DGEMM)("N","N",&r,&s.core,&r,&one,a,&ld,x,&ld,&zero,b,&ld);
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

static int dc_collinear(int atom, int *offset, double *****hks, double ****overlap,
                        double **cache, int rebuild, double ***energy, DcPoles *residues)
{
  DcSpace s = dc_space(atom,offset,overlap,cache,rebuild);
  dc_poles(residues,s,atom,offset,0);
  int r = s.n-s.first+1, center = M2G[atom];
  int last = FNAN[center]+SNAN[center];
  double **h, **c;
  DC_MATRIX(h,s.n);
  DC_MATRIX(c,s.n);
  for (int spin=0; spin<=SpinP_switch; spin++){
    local_cluster_matrix(atom,offset,last,hks[spin],&h[1][1],s.n+1);
    dc_real_solve(s,h,c);
    memcpy(energy[spin][atom],s.values+1,sizeof(double)*r);
    dc_store_poles(residues,atom,spin,s.n,c,NULL);
  }
  dc_free_rows(h,h[0]);
  dc_free_rows(c,c[0]);
  dc_release(s,cache);
  return r;
}

/* Transpose a leading rectangle with rows <= cols in the square
   workspace. No conjugation is involved in changing storage order. */
static void dc_transpose(dcomplex **a, int rows, int cols)
{
  for (int i=1; i<=rows; i++){
    for (int j=i+1; j<=cols; j++){
      dcomplex z = a[i][j];
      if (j<=rows) a[i][j] = a[j][i];
      a[j][i] = z;
    }
  }
}

/* A real overlap vector multiplies both parts of each spinor.
   Vectorize independent columns and retain orbital summation order. */
static void dc_spin_row(int cols, int count, const double *weight, int stride,
                        dcomplex **src, int step, dcomplex *dst)
{
  enum { block = 16 };
  for (int j=1; j<=cols; j+=block){
    int width = cols-j+1<block ? cols-j+1 : block;
    double re[block]={0}, im[block]={0};
    for (int k=0; k<count; k++){
      const dcomplex *row = src[k*step]+j;
      double x = weight[(size_t)k*stride];
#pragma omp simd
      for (int l=0; l<width; l++){
        re[l] += row[l].r*x;
        im[l] += row[l].i*x;
      }
    }
    for (int l=0; l<width; l++) dst[j+l] = (dcomplex){re[l],im[l]};
  }
}

/* The full basis groups spins in two blocks. The retained space
   interleaves them, including after spatial overlap modes are removed. */
static void dc_spinor_solve(DcSpace s, dcomplex **h, dcomplex **c)
{
  int n = s.n, r = n-s.first+1, full = 2*n, kept = 2*r;
  dc_transpose(h,full,full);
  for (int pass=0; pass<2; pass++){
    dcomplex **src = pass ? c : h, **dst = pass ? h : c;
    int cols = pass ? kept : full;
    for (int i=0; i<r; i++)
      for (int spin=0; spin<2; spin++)
        dc_spin_row(cols,n,&s.x[1][s.first+i],n+1,src+1+spin*n,1,dst[2*i+1+spin]);
    if (!pass) dc_transpose(c,kept,full);
  }
  EigenBand_lapack(h,s.values,kept,kept,1);
  for (int i=1; i<=s.core; i++)
    for (int spin=0; spin<2; spin++)
      dc_spin_row(kept,r,&s.x[i][s.first],1,h+1+spin,2,c[i+spin*n]);
}

static int dc_imaginary(void)
{
  return SO_switch || Hub_U_switch || Constraint_NCS_switch ||
         Zeeman_NCS_switch || Zeeman_NCO_switch;
}

static dcomplex **dc_noncollinear(DcSpace s, int atom, const int *offset,
                                  double *****hks, double *****imaginary)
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
  dc_spinor_solve(s,h,c);
  dc_free_rows(h,h[0]);
  return c;
}

static int dc_spinor_cluster(int atom, int *offset, double *****hks, double *****imaginary,
                             double ****overlap, double **cache, int rebuild, double **energy,
                             DcPoles *density)
{
  DcSpace s = dc_space(atom,offset,overlap,cache,rebuild);
  int r = s.n-s.first+1;
  dc_poles(density,s,atom,offset,1);
  dcomplex **c = dc_noncollinear(s,atom,offset,hks,imaginary);
  memcpy(energy[atom],s.values+1,sizeof(double)*2*r);
  dc_store_poles(density,atom,0,s.n,NULL,c);
  dc_free_rows(c,c[0]);
  dc_release(s,cache);
  return r;
}

typedef struct {
  int *count;
  double ***collinear;
  double **spinor;
  DcPoles *poles;
} DcSpectrum;

static void dc_clusters(double *****hks, double *****imaginary, double ****overlap,
                        double ***cache, int rebuild, DcSpectrum out)
{
#pragma omp parallel if(cache!=NULL)
  {
    int *offset = Force_Zeros(List_YOUSO[2],sizeof(*offset));
#pragma omp for schedule(static,1)
    for (int atom=1; atom<=Matomnum; atom++){
      double start, end;
      dtime(&start);
      double **saved = cache ? cache[atom] : NULL;
      if (out.collinear)
        out.count[atom] = dc_collinear(atom,offset,hks,overlap,saved,rebuild,
                                      out.collinear,out.poles+atom);
      else {
        out.count[atom] = dc_spinor_cluster(atom,offset,hks,imaginary,overlap,saved,rebuild,
                                           out.spinor,out.poles+atom);
      }
      dtime(&end);
      time_per_atom[M2G[atom]] += end-start;
    }
    free(offset);
  }
}

#undef DC_MATRIX
#endif
