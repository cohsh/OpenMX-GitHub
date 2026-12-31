/* Independent checks of mesh multiplicities, cache lifetimes and the
   mapping from a distributed matrix to contiguous eigenstate columns. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "../source/openmx_common.h"
#include "../source/band_solver.h"
#include <complex.h>

/* Independent reference: sum every image explicitly with complex arithmetic.
   Two orbital counts, interleaved translations and padded state columns
   distinguish a repeated atom from a repeated packed matrix position. */
static int projection_check(void)
{
  int species[] = {0,0,1}, widths[] = {2,1}, offsets[] = {0,1,3};
  int counts[] = {0,3,2}, a[] = {1,2,1,2}, b[] = {2,1,2};
  int *neighbors[] = {NULL,a,b};
  int u[] = {0,1,2,2}, v[] = {0,2,1}, *images[] = {NULL,u,v};
  int zero[4] = {0}, plus[4] = {0,1}, minus[4] = {0,-1};
  int *cells[] = {zero,plus,minus};
  atomnum = 2;
  WhatSpecies = species;
  Spe_Total_CNO = widths;
  FNAN = counts;
  natn = neighbors;
  ncn = images;
  atv_ijk = cells;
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
  atomnum = 0;
  WhatSpecies = Spe_Total_CNO = FNAN = NULL;
  natn = ncn = atv_ijk = NULL;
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

/* The shape lists the input rows and columns, then those of the output.
   Process coordinates follow the row-major order of the solver grid. */
static int spinor_check(int rank, const int shape[4])
{
  enum { n=5 };
  int species[] = {0,0,1}, widths[] = {2,n-2};
  atomnum = 2;
  WhatSpecies = species;
  Spe_Total_CNO = widths;
  np_rows = shape[0];
  np_cols = shape[1];
  np_rows2 = shape[2];
  np_cols2 = shape[3];
  my_prow = rank/np_cols;
  my_pcol = rank % np_cols;
  my_prow2 = rank/np_cols2;
  my_pcol2 = rank % np_cols2;
  nblk = 2;
  nblk2 = 3;
  na_rows = na_cols = na_rows2 = na_cols2 = 0;
  for (int i=0; i<n; ++i){
    na_rows += owned(i,nblk,np_rows,my_prow);
    na_cols += owned(i,nblk,np_cols,my_pcol);
  }
  for (int i=0; i<2*n; ++i){
    na_rows2 += owned(i,nblk2,np_rows2,my_prow2);
    na_cols2 += owned(i,nblk2,np_cols2,my_pcol2);
  }

  dcomplex src[3][n*n], out[4*n*n+1];
  double re[3][n*n], im[3][n*n];
  for (int p=0; p<3; ++p){
    int k = 0;
    for (int j=0; j<n; ++j){
      if (!owned(j,nblk,np_cols,my_pcol)) continue;
      for (int i=0; i<n; ++i){
        if (!owned(i,nblk,np_rows,my_prow)) continue;
        src[p][k] = entry(p,i,j);
        re[p][k] = src[p][k].r;
        im[p][k] = src[p][k].i;
        ++k;
      }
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
    for (int j=0; j<2*n; ++j){
      if (!owned(j,nblk2,np_cols2,my_pcol2)) continue;
      for (int i=0; i<2*n; ++i){
        if (!owned(i,nblk2,np_rows2,my_prow2)) continue;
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
        ++k;
      }
    }
    failed |= k!=na_rows2*na_cols2 || out[k].r!=-999 || out[k].i!=-999;
  }
  atomnum = 0;
  na_rows = na_cols = na_rows2 = na_cols2 = 0;
  WhatSpecies = Spe_Total_CNO = NULL;
  Overlap_Band_NC_Ss2(NULL, NULL, mpi_comm_level1);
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
     square grids, an empty input column and a change of grid shape. */
  const int shapes[][4] = {{ranks,1,1,ranks}, {1,ranks,ranks,1},
                           {2,2,2,2}, {2,2,4,1}, {1,4,2,2}};
  for (int s=0; s<(ranks==4 ? 5 : 2); s++) failed |= spinor_check(rank, shapes[s]);
  MPI_Allreduce(MPI_IN_PLACE, &failed, 1, MPI_INT, MPI_MAX, mpi_comm_level1);
  if (rank==0) printf("Band checks on %d ranks %s\n", ranks, failed ? "failed" : "passed");
  MPI_Finalize();
  return failed ? EXIT_FAILURE : EXIT_SUCCESS;
}
