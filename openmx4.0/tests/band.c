/* Independent checks of mesh multiplicities, cache lifetimes and the
   mapping from a distributed matrix to contiguous eigenstate columns. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "../source/openmx_common.h"
#include "../source/band_solver.h"
#include <complex.h>

/* Two atoms of different species. Their neighbor lists interleave the
   atoms and the periodic images. Each check supplies its orbital counts
   and translations. */
static int species[] = {0,0,1}, counts[] = {0,3,2};
static int first_atoms[] = {1,2,1,2}, second_atoms[] = {2,1,2};
static int first_cells[] = {0,1,2,2}, second_cells[] = {0,2,1};
static int *neighbors[] = {NULL,first_atoms,second_atoms};
static int *images[] = {NULL,first_cells,second_cells};

static void set_atoms(int *widths, int **cells)
{
  atomnum = 2;
  WhatSpecies = species;
  Spe_Total_CNO = widths;
  FNAN = counts;
  natn = neighbors;
  ncn = images;
  atv_ijk = cells;
}

static void clear_atoms(void)
{
  atomnum = 0;
  WhatSpecies = Spe_Total_CNO = FNAN = NULL;
  natn = ncn = atv_ijk = NULL;
}

/* Independent reference: sum every image explicitly with complex arithmetic.
   Two orbital counts, interleaved translations and padded state columns
   distinguish a repeated atom from a repeated packed matrix position. */
static int projection_check(void)
{
  int widths[] = {2,1}, offsets[] = {0,1,3};
  int zero[4] = {0}, plus[4] = {0,1}, minus[4] = {0,-1};
  int *cells[] = {zero,plus,minus};
  set_atoms(widths, cells);
  dcomplex x[9], y[9];
  double re[16] = {0}, im[16] = {0}, ed[16] = {0}, energy[] = {-1.5,0.25};
  for (int i=0; i<9; i++){
    x[i] = (dcomplex){i+1, 3-i};
    y[i] = (dcomplex){4-i, 2*i};
  }
  BandProjection input = {2,3,x,y,NULL,NULL,energy};
  int failed = band_project_density(&input, offsets, 0.25, 0, 0, 1, re, im, ed)!=4;
  /* Accumulation into nonempty blocks must preserve the first k point. */
  failed |= band_project_density(&input, offsets, 0.25, 0, 0, 0.5, re, NULL, NULL)!=4;
  int p = 0;
  for (int atom=1; atom<=2; atom++){
    for (int h=0; h<=counts[atom]; h++){
      int other = neighbors[atom][h];
      double complex phase = cexp(I*0.5*acos(-1.0)*cells[images[atom][h]][1]);
      for (int i=0; i<widths[species[atom]]; i++){
        for (int j=0; j<widths[species[other]]; j++, p++){
          double complex sum = 0, weighted = 0;
          for (int k=0; k<2; k++){
            dcomplex l = x[(offsets[atom]+i-1)*3+k], r = y[(offsets[other]+j-1)*3+k];
            double complex product = phase*conj(l.r+I*l.i)*(r.r+I*r.i);
            sum += product;
            weighted += product*energy[k];
          }
          failed |= !(cabs(re[p]/1.5+I*im[p]-sum)<1e-12 && fabs(ed[p]-creal(weighted))<1e-12);
        }
      }
    }
  }
  input.states = 0;
  failed |= band_project_density(&input, offsets, 0, 0, 0, 1, NULL, NULL, NULL)!=0;
  clear_atoms();
  return failed || p!=16;
}

static int mesh_check(void)
{
  int cells[4][3], *rows[4][3], **map[4], weights[12];
  double xyz[3][12], *axes[] = {xyz[0], xyz[1], xyz[2]}, sum;
  for (int i=0; i<4; i++){
    map[i] = rows[i];
    for (int j=0; j<3; j++) rows[i][j] = &cells[i][j];
  }

  /* Four by three has two inversion-fixed points on a Gamma-centered
     mesh, and none on the half-step mesh. Spinors use every point. */
  for (int mode=1; mode<=3; mode++){
    way_of_kpoint = mode;
    for (int nc=0; nc<=1; nc++){
      if (mode==2 && !nc) continue;
      int expected = nc ? 12 : (mode==3 ? 7 : 6);
      int total = band_mesh(nc ? BAND_NONCOLLINEAR : BAND_COLLINEAR,
                            4, 3, 1, map, weights, axes, &sum);
      if (total!=expected || sum!=12.0) return 1;
      for (int i=0; i<total; i++){
        if ((nc && weights[i]!=1) || xyz[2][i]!=0.0) return 1;
      }
      double first = mode==3 ? 0.0 : -0.375;
      if (mode!=2) first += Shift_K_Point;
      if (fabs(xyz[0][0]-first)>1.0e-15) return 1;
    }
  }
  return 0;
}

static int cache_check(int rank)
{
  BandCache cache = {0};
  int failed = 0;
  Band_Cache_MiB = 1;
  for (int step=1; step<=2; step++){
    band_prepare(&cache, step, 5, 5, 3, 2, 0, 2, MPI_COMM_WORLD);
    failed |= !band_vectors_ready(&cache) || !band_overlap(&cache, 0, 0, NULL).transform;
    failed |= band_gather_overlap(&cache, 0)!=(step==1);
  }
  if (!failed){
    dcomplex input[25], output[25] = {{0}};
    for (int i=0; i<25; i++) input[i] = (dcomplex){i+1, -i};
    for (int s=0; s<2; s++)
      for (int k=0; k<2; k++){
        dcomplex *p = band_vectors(&cache, s, k);
        band_pack_vectors(p, input, 5, 3);
        p[0].r = 2*s+k;
      }
    dcomplex *p = band_vectors(&cache, 0, 1);
    band_unpack_vectors(output, p, 5, 3);
    for (int i=0; i<25; i++){
      if (output[i].r!=(i%5<3 ? i+1 : 0) || output[i].i!=(i%5<3 ? -i : 0)) failed = 1;
    }
  }

  /* One MiB fits the vectors alone. One oversized rank must force
     recomputation on all ranks, including those with small matrices. */
  band_prepare(&cache, 3, 256, 256, 4, 1, 0, 1, MPI_COMM_WORLD);
  failed |= !band_vectors_ready(&cache) || band_overlap(&cache, 0, 0, NULL).transform!=NULL;
  int order = rank==0 ? 512 : 5;
  band_prepare(&cache, 4, order, order, order, 1, 0, 1, MPI_COMM_WORLD);
  failed |= band_vectors_ready(&cache);

  /* Four 128-square transforms fit in one MiB. Rank zero needs five.
     Other ranks can release a provisional vector to retain their point. */
  dcomplex scratch;
  int points = rank ? 1 : 5;
  for (int step=5; step<=6; ++step){
    band_prepare(&cache, step, 128, 256, 256, 1, rank, points, MPI_COMM_WORLD);
    failed |= band_vectors_ready(&cache) || !band_gather_overlap(&cache, 0)
                                         || !band_gather_overlap(&cache, 1);
    for (int k=0; k<points; ++k){
      BandOverlap s = band_overlap(&cache, k, 0, &scratch);
      failed |= s.build!=(step==5 || k>=4) || (s.transform==&scratch)!=(k>=4);
      if (s.build) s.transform[0].r = k;
      BandOverlap replay = band_overlap(&cache, k, 1, &scratch);
      failed |= replay.build!=(k>=4) || replay.transform[0].r!=k;
    }
  }
  /* After redistribution only rank zero has work. Both transforms fit.
     Replay can skip the gather, even in the first iteration. */
  for (int step=7; step<=9; ++step){
    band_prepare(&cache, step, 128, 256, 256, 1, step==9 && !rank, rank ? 0 : 2, MPI_COMM_WORLD);
    failed |= band_vectors_ready(&cache) || band_gather_overlap(&cache, 1)
                                         || band_gather_overlap(&cache, 0)!=(step!=8);
  }
  Band_Cache_MiB = 0;
  band_prepare(&cache, 10, 128, 256, 256, 1, !rank, rank ? 0 : 2, MPI_COMM_WORLD);
  failed |= !band_gather_overlap(&cache, 1) || !band_overlap(&cache, 0, 1, &scratch).build;
  /* Full vectors leave space for three of the four transforms. */
  Band_Cache_MiB = 1;
  band_prepare(&cache, 11, 128, 128, 32, 1, 0, 4, MPI_COMM_WORLD);
  failed |= !band_vectors_ready(&cache) || cache.overlap_points!=3;
  failed |= !band_gather_overlap(NULL, 1) || !band_overlap(NULL, 0, 1, &scratch).build;
  band_release(&cache);
  return failed;
}

static int distribution_check(int rank, int ranks)
{
  /* A 1 by P grid with unit blocks assigns every P-th column to a rank. */
  enum { n = 7, states = 3 };
  dcomplex source[n*n], dest[n*states];
  int columns = 0;
  for (int j=rank; j<n; j+=ranks){
    for (int i=0; i<n; i++) source[n*columns+i] = (dcomplex){10*j+i, j-2*i};
    columns++;
  }
  int *lo = malloc(sizeof(*lo)*2*ranks);
  if (!lo) MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
  int *hi = lo+ranks;
  band_partition(states, ranks, lo, hi);
  BandGrid grid = band_grid_open(MPI_COMM_WORLD, 0, rank, n, columns, 1, BAND_COLLINEAR);
  band_collect_vectors(&grid, MPI_COMM_WORLD, n, states, lo, hi, source, dest, 0);
  int failed = 0, at = 0;
  for (int j=0; j<n; j++){
    for (int i=lo[rank]-1; i<hi[rank]; i++){
      dcomplex value = dest[at++];
      if (value.r!=10*j+i || value.i!=j-2*i) failed = 1;
    }
  }
  MPI_Allreduce(MPI_IN_PLACE, &at, 1, MPI_INT, MPI_SUM, MPI_COMM_WORLD);
  band_grid_close(&grid);
  free(lo);
  return failed || at!=n*states;
}

/* Independent reference in global coordinates. The input and output
   use separate process grids, with unequal blocks and an odd order. */
static dcomplex entry(int part, int i, int j)
{
  return (dcomplex){100*(part+1)+10*i+j, 20*part+3*i-2*j+1};
}

static int owned(int index, int block, int processes, int coordinate)
{
  return (index/block) % processes==coordinate;
}

/* Block-cyclic storage of one square matrix on this process. Process
   coordinates follow the row-major order of the solver grid. */
typedef struct { int order, block, rows, cols, row, col, local_rows, local_cols; } Layout;

static Layout layout(int order, int block, const int shape[2], int rank)
{
  Layout grid = {order, block, shape[0], shape[1], rank/shape[1], rank % shape[1], 0, 0};
  for (int i=0; i<order; ++i){
    grid.local_rows += owned(i, block, grid.rows, grid.row);
    grid.local_cols += owned(i, block, grid.cols, grid.col);
  }
  return grid;
}

/* Global coordinates of the stored elements in column-major order. The
   walk starts from row -1 of column 0 and returns zero after the last. */
typedef struct { int row, col; } Element;

static int next_element(const Layout *grid, Element *at)
{
  do {
    if (++at->row==grid->order){
      at->row = 0;
      ++at->col;
    }
    if (at->col==grid->order) return 0;
  } while (!owned(at->row, grid->block, grid->rows, grid->row)
           || !owned(at->col, grid->block, grid->cols, grid->col));
  return 1;
}

/* Use the layout for the matrices of one spin block. */
static void set_grid(const Layout *grid)
{
  nblk = grid->block;
  np_rows = grid->rows;
  np_cols = grid->cols;
  my_prow = grid->row;
  my_pcol = grid->col;
  na_rows = grid->local_rows;
  na_cols = grid->local_cols;
}

/* The shape lists the input rows and columns, then those of the output. */
static int spinor_check(int rank, const int shape[4])
{
  enum { n=5 };
  int widths[] = {2,n-2};
  set_atoms(widths, NULL);
  Layout block = layout(n, 2, shape, rank), spinor = layout(2*n, 3, shape+2, rank);
  set_grid(&block);
  nblk2 = spinor.block;
  np_rows2 = spinor.rows;
  np_cols2 = spinor.cols;
  my_prow2 = spinor.row;
  my_pcol2 = spinor.col;
  na_rows2 = spinor.local_rows;
  na_cols2 = spinor.local_cols;

  dcomplex src[3][n*n], out[4*n*n+1];
  double re[3][n*n], im[3][n*n];
  for (int p=0; p<3; ++p){
    Element at = {-1,0};
    for (int k=0; next_element(&block, &at); ++k){
      src[p][k] = entry(p,at.row,at.col);
      re[p][k] = src[p][k].r;
      im[p][k] = src[p][k].i;
    }
  }

  int failed = 0;
  for (int test=0; test<4; ++test){
    for (int k=0; k<=4*n*n; ++k) out[k] = (dcomplex){-999,-999};
    switch (test){
      case 0: Hamiltonian_Band_NC_Hs2(src[0],src[1],src[2],out,mpi_comm_level1); break;
      case 1: Hamiltonian_Cluster_NC_Hs2(re[0],re[1],re[2],im[0],im[1],im[2],out); break;
      case 2: Overlap_Band_NC_Ss2(src[0],out,mpi_comm_level1); break;
      case 3: Overlap_Cluster_NC_Ss2(re[0],out); break;
    }
    int k = 0;
    for (Element at = {-1,0}; next_element(&spinor, &at); ++k){
      int i = at.row, j = at.col;
      dcomplex z = {0,0};
      if (test>=2){
        if (i/n==j/n) z = entry(0,i % n,j % n);
        if (test==3) z.i = 0;
      }
      else if (i/n==j/n) z = entry(i/n,i % n,j % n);
      else if (i<n) z = entry(2,i,j-n);
      else {
        z = entry(2,j,i-n);
        z.i = -z.i;
      }
      failed |= out[k].r!=z.r || out[k].i!=z.i;
    }
    failed |= k!=na_rows2*na_cols2 || out[k].r!=-999 || out[k].i!=-999;
  }
  clear_atoms();
  na_rows = na_cols = na_rows2 = na_cols2 = 0;
  Overlap_Band_NC_Ss2(NULL, NULL, mpi_comm_level1);
  return failed;
}

static double source(int part, int atom, int h, int i, int j)
{
  return 1+part+0.5*atom-0.25*h+0.125*i*(j+1)-0.0625*j*part;
}

/* Explicit Bloch sums in global coordinates. Atomic blocks straddle the
   distribution width and the packed order differs from the atom order.
   An imaginary source accumulates into an existing matrix. */
static int assembly_check(int rank, const int shape[4])
{
  enum { n=5 };
  int widths[] = {3,2}, offsets[] = {0,1,4}, order[] = {0,2,1};
  int zero[4] = {0}, first[4] = {0,1,0,-1}, second[4] = {0,-1,2,0};
  int *cells[] = {zero,first,second};
  const double k[] = {0.25,0.125,-0.375};
  set_atoms(widths, cells);
  Layout grid = layout(n, 2, shape, rank);
  set_grid(&grid);

  double values[3][44];
  int p = 0;
  for (int index=1; index<=2; ++index){
    int atom = order[index];
    for (int h=0; h<=counts[atom]; ++h)
      for (int i=0; i<widths[species[atom]]; ++i)
        for (int j=0; j<widths[species[neighbors[atom][h]]]; ++j, ++p)
          for (int part=0; part<3; ++part) values[part][p] = source(part,atom,h,i,j);
  }
  dcomplex x[n*n+1], y[n*n+1];
  for (int i=0; i<=n*n; ++i) x[i] = y[i] = (dcomplex){7,7};
  BandBlock both[] = {{values[0],x,0}, {values[1],y,0}}, extra = {values[2],x,1};
  band_build(offsets, order, k[0], k[1], k[2], both, 2);
  band_build(offsets, order, k[0], k[1], k[2], &extra, 1);

  int failed = p!=44, at = 0;
  for (Element e = {-1,0}; next_element(&grid, &e); ++at){
    double complex mixed = 0, plain = 0;
    for (int atom=1; atom<=2; ++atom){
      for (int h=0; h<=counts[atom]; ++h){
        int other = neighbors[atom][h], *cell = cells[images[atom][h]];
        int i = e.row-offsets[atom]+1, j = e.col-offsets[other]+1;
        if (i<0 || i>=widths[species[atom]] || j<0 || j>=widths[species[other]]) continue;
        double complex phase = cexp(2*I*acos(-1.0)*(k[0]*cell[1]+k[1]*cell[2]+k[2]*cell[3]));
        mixed += (source(0,atom,h,i,j)+I*source(2,atom,h,i,j))*phase;
        plain += source(1,atom,h,i,j)*phase;
      }
    }
    failed |= !(cabs(x[at].r+I*x[at].i-mixed)<1e-12 && cabs(y[at].r+I*y[at].i-plain)<1e-12);
  }
  failed |= at!=na_rows*na_cols || x[at].r!=7 || x[at].i!=7 || y[at].r!=7 || y[at].i!=7;
  clear_atoms();
  na_rows = na_cols = 0;
  return failed;
}

/* Local state 2 is deliberately empty. State 3 at the chemical
   potential has occupation 1/2 and must survive on the same rank. */
static int occupation_check(void)
{
  int spin = 0, hole = 2, failed = 0;
  double energy[] = {0, -2, -1, 0, 40, 50};
  ChemP = 0;
  Beta = 1;
  empty_occupation_num = 1;
  empty_occupation_spin = &spin;
  empty_occupation_orbital = &hole;
  for (int mode=BAND_COLLINEAR; mode<=BAND_NONCOLLINEAR; mode++){
    dcomplex v[10];
    for (int i=0; i<10; i++) v[i] = (dcomplex){1,-2};
    empty_occupation_flag = 1;
    failed |= band_weight_vectors(mode, spin, 2, 5, 2, 5, 1, 2, energy, v)!=4;
    for (int i=0; i<10; i+=5){
      failed |= v[i].r!=0 || v[i].i!=0;
      failed |= v[i+1].r!=1 || v[i+1].i!=-2;
      failed |= v[i+4].r!=1 || v[i+4].i!=-2;
    }
    empty_occupation_flag = 0;
    failed |= band_weight_vectors(mode, spin, 2, 5, 2, 5, 1, 1, energy, v)!=3;
    failed |= band_weight_vectors(mode, spin, 2, 5, 2, 5, 0, 1, energy, v)!=4;
    failed |= band_weight_vectors(mode, spin, 2, 1, 2, 0, 1, 1, NULL, NULL)!=0;
  }
  empty_occupation_num = 0;
  empty_occupation_spin = empty_occupation_orbital = NULL;
  return failed;
}

int main(int argc, char **argv)
{
  int rank, ranks;
  MPI_Init(&argc, &argv);
  mpi_comm_level1 = MPI_COMM_WORLD;
  MPI_Comm_rank(mpi_comm_level1, &rank);
  MPI_Comm_size(mpi_comm_level1, &ranks);
  scf_eigen_lib_flag = 1;
  int failed = mesh_check();
  failed |= cache_check(rank);
  failed |= distribution_check(rank, ranks);
  failed |= projection_check();
  failed |= occupation_check();
  /* Rows to columns and back for any rank count. Four ranks also use
     square grids, an empty input column and a change of grid shape.
     The Bloch sums use the input grid of each shape. */
  const int shapes[][4] = {{ranks,1,1,ranks}, {1,ranks,ranks,1},
                           {2,2,2,2}, {2,2,4,1}, {1,4,2,2}};
  for (int s=0; s<(ranks==4 ? 5 : 2); s++){
    failed |= spinor_check(rank, shapes[s]);
    failed |= assembly_check(rank, shapes[s]);
  }
  MPI_Allreduce(MPI_IN_PLACE, &failed, 1, MPI_INT, MPI_MAX, mpi_comm_level1);
  if (rank==0) printf("Band checks on %d ranks %s\n", ranks, failed ? "failed" : "passed");
  MPI_Finalize();
  return failed ? EXIT_FAILURE : EXIT_SUCCESS;
}
