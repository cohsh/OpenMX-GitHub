#ifndef OPENMX_TRAN_POISSON_LINE_H
#define OPENMX_TRAN_POISSON_LINE_H

typedef struct {
  double step2;
  size_t first;
} TRAN_LineGrid;

static inline TRAN_LineGrid TRAN_Line_Grid(int rank, int ranks)
{
  TRAN_LineGrid grid = {Dot_Product(gtv[1], gtv[1]), FFT_CB_Start(rank, ranks)};
  return grid;
}

/* Each transverse Fourier mode gives one tridiagonal system. The
   callers supply the source prefactor and the two boundary conditions. */
static inline void TRAN_Prepare_Line(size_t index, int *k2, int *k3, double da2,
                                     double source, double *re, double *im,
                                     dcomplex *lower, dcomplex *diag, dcomplex *upper,
                                     dcomplex *rhs)
{
  int k1;
  double g2 = FFT_CB_Norm2(index, &k1, k2, k3);
  for (int i=0; i<Ngrid1; i++){
    if (i+1<Ngrid1) lower[i] = upper[i] = (dcomplex){1.0, 0.0};
    diag[i] = (dcomplex){-2.0-da2*g2, 0.0};
    if (*k2==0 && *k3==0) re[i] *= TRAN_Poisson_Gpara_Scaling;
    rhs[i] = (dcomplex){source*re[i], source*im[i]};
  }
}

static inline void TRAN_Solve_Line(dcomplex *lower, dcomplex *diag, dcomplex *upper,
                                   dcomplex *rhs, double *re, double *im)
{
  INTEGER n=Ngrid1, nrhs=1, info;
  F77_NAME(zgtsv,ZGTSV)(&n, &nrhs, lower, diag, upper, rhs, &n, &info);
  if (info!=0){
    fprintf(stderr, "Tridiagonal Poisson solve failed with INFO=%d.\n", (int)info);
    MPI_Abort(mpi_comm_level1, EXIT_FAILURE);
    exit(EXIT_FAILURE);
  }
  for (int i=0; i<n; i++){
    re[i] = rhs[i].r;
    im[i] = rhs[i].i;
  }
}

#endif
