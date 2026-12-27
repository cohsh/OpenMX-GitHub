/**********************************************************************
  Poisson_ESM.c:

     Poisson_ESM.c is a subroutine to solve Poisson's equations
     for effective screening medium (ESM) method calculations.

  References for ESM method:

     [1] M.Otani and O.Sugino, PRB 73, 115407 (2006).
     [2] O.Sugino et al., Surf.Sci., 601, 5237 (2007).
     [3] M.Otani et al., J.Phys.Soc.Jp., 77, 024802 (2008).
     [4] T. Ohwaki et al., J. Chem. Phys., 136, 134101 (2012).

  Log of Poisson_ESM.c:

     01/10/2011  Released by T.Ohwaki and M.Otani
     01/05/2012  Revised by T.Ohwaki (for new division structure)
     04/06/2012  Revised by T.Ohwaki
     01/31/2019  modified by AdvanceSoft
     09/13/2019  modified by S.Hagiwara

***********************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "openmx_common.h"
#include "fft_grid.h"
#include "mpi.h"
#include <fftw3.h>

/* The slab normal is the first lattice vector, with Cartesian components
   selected by ESM.direction. The other two indices span the slab. */
typedef struct {
  double z0, z1, scale;
} ESM_Cell;

typedef struct {
  fftw_complex *in, *out;
  fftw_plan plan;
} ESM_Transform;

static const double pi2 = 2.0*PI;
static const double pi4 = 4.0*PI;

static void transform_line(ESM_Transform *fft, double *re, double *im)
{
  for (int k=0; k<Ngrid1; k++){
    fft->in[k][0] = re[k];
    fft->in[k][1] = im[k];
  }
  fftw_execute(fft->plan);
  for (int k=0; k<Ngrid1; k++){
    re[k] = fft->out[k][0];
    im[k] = fft->out[k][1];
  }
}

static double normal_position(int index)
{
  return (double)index*tv[1][ESM_direction]/(double)Ngrid1;
}

static dcomplex normal_phase(int k, double z0, double *gz)
{
  *gz = OpenMX_FFT_Index(k, Ngrid1)*rtv[1][ESM_direction];
  const double sine = sin(*gz*z0);
  const double cosine = cos(*gz*z0);
  return (dcomplex){cosine, sine};
}

/* Shift the charge to the slab origin. The opposite phase restores the
   potential to the original mesh and normalizes its forward transform. */
static void shift_origin(double *re, double *im, double z0, int restore)
{
  for (int k=0; k<Ngrid1; k++){
    double gz;
    dcomplex phase = normal_phase(k, z0, &gz);
    dcomplex value = Cmul((dcomplex){re[k], im[k]}, restore ? phase : Conjg(phase));
    re[k] = restore ? value.r/(double)Ngrid1 : value.r;
    im[k] = restore ? value.i/(double)Ngrid1 : value.i;
  }
}

/* Retain the order of division, exponential weighting and normalization
   in the boundary terms. The two-metal case includes these factors in
   its divisor. */
static void accumulate(double sum[2], dcomplex value, double divisor,
                       double weight, double scale)
{
  sum[0] += value.r/divisor*weight*scale;
  sum[1] += value.i/divisor*weight*scale;
}

static void in_plane_terms(double sum[4][2], const ESM_Cell *cell,
                           dcomplex rho, dcomplex phase, double gp, double gz, double g2)
{
  const double z0 = cell->z0, z1 = cell->z1;
  const dcomplex a = {gp*phase.r - gz*phase.i, gp*phase.i + gz*phase.r};
  const dcomplex b = {gp*phase.r + gz*phase.i, gp*phase.i - gz*phase.r};

  if (ESM_switch==2 || ESM_switch==4){
    const double d1 = g2*exp(gp*(z1-z0))/cell->scale;
    const double d2 = g2*exp(gp*(z0-z1))/cell->scale;
    accumulate(sum[0], Cmul(rho, a), d1, 1.0, 1.0);
    accumulate(sum[1], Cmul(rho, b), d2, 1.0, 1.0);
    accumulate(sum[2], Cmul(rho, Conjg(a)), d1, 1.0, 1.0);
    accumulate(sum[3], Cmul(rho, Conjg(b)), d2, 1.0, 1.0);
  }
  else {
    const int metal = ESM_switch==3;
    const double weight = metal ? exp(gp*(z1-z0)) : 1.0;
    accumulate(sum[0], Cmul(rho, a), g2, weight, cell->scale);
    if (metal) accumulate(sum[1], Cmul(rho, b), g2, exp(gp*(z0-z1)), cell->scale);
    accumulate(sum[metal ? 2 : 1], Cmul(rho, Conjg(a)), g2, 1.0, cell->scale);
  }
}

/* The in-plane average has its own analytic G_parallel = 0 limit. */
static void average_terms(double sum[4][2], double scale,
                          dcomplex rho, dcomplex phase, double gz, double gz2)
{
  const double c = phase.r, s = phase.i;
  const dcomplex negative = {-s, c}, positive = {s, c};
  if (ESM_switch==1){
    accumulate(sum[0], Cmul(rho, negative), gz, 1.0, scale);
    accumulate(sum[1], Cmul(rho, positive), gz, 1.0, scale);
    accumulate(sum[2], RCmul(c, rho), gz2, 1.0, scale);
  }
  else {
    accumulate(sum[0], Cmul(rho, phase), gz2, 1.0, scale);
    if (ESM_switch==3){
      accumulate(sum[1], Cmul(rho, positive), gz, 1.0, scale);
      accumulate(sum[2], Cmul(rho, negative), gz, 1.0, scale);
    }
    else {
      accumulate(sum[1], Cmul(rho, Conjg(phase)), gz2, 1.0, scale);
      accumulate(sum[2], RCmul(s, rho), gz, 1.0, scale);
      accumulate(sum[3], (dcomplex){-rho.i*c, rho.r*c}, gz, 1.0, scale);
    }
  }
}

static void in_plane_correction(double *line[2], int k, double z, double gp,
                                const ESM_Cell *cell, double sum[4][2])
{
  const double z0 = cell->z0, z1 = cell->z1;
  if (ESM_switch==1){
    const double a = -pi2*exp(gp*(z-z0))/gp;
    const double b = -pi2*exp(-gp*(z+z0))/gp;
    for (int j=0; j<2; j++) line[j][k] += a*sum[0][j] + b*sum[1][j];
  }
  else if (ESM_switch==2 || ESM_switch==4){
    const double a = -pi4/gp/(1.0-exp(-4.0*gp*z1));
    const double b = exp(gp*(z-z1)) - exp(-gp*(z+3.0*z1));
    const double c = exp(gp*(z-3.0*z1)) - exp(-gp*(z+z1));
    for (int j=0; j<2; j++)
      line[j][k] += a*(b*(sum[0][j]+sum[1][j]) + c*(sum[2][j]+sum[3][j]));
  }
  else {
    const double a = -pi2*exp(gp*(z-z1))/gp;
    const double b = pi2*(exp(gp*(z-z0-2.0*z1))-exp(-gp*(z+z0)))/gp;
    for (int j=0; j<2; j++) line[j][k] += a*(sum[0][j]+sum[1][j]) + b*sum[2][j];
  }
}

static double average_correction(double z, int j, double charge, const ESM_Cell *cell,
                                 double sum[4][2])
{
  const double z0 = cell->z0, z1 = cell->z1;
  if (ESM_switch==3)
    return -pi2*(z*z + 2.0*z0*z)*charge*cell->scale
           -pi4*sum[0][j] - pi4*(z-z1)*sum[1][j] - pi4*(z1-z0)*sum[2][j];

  double value = -pi2*(z*z)*charge*cell->scale;
  if (ESM_switch==1)
    return value - pi2*(z-z0)*sum[0][j] - pi2*(z+z0)*sum[1][j] - pi4*sum[2][j];

  value = value - pi2*(z+z1)/z1*sum[0][j] + pi2*(z-z1)/z1*sum[1][j]
                + pi4*(z1-z0)*sum[2][j] - pi4*(z1-z0)*sum[3][j]*z/z1;
  if (j==0) value -= 0.5*V_ESM*(z-z1)/z1;
  return value;
}

static double average_slope(double z, int j, double charge, const ESM_Cell *cell,
                            double sum[4][2])
{
  const double z0 = cell->z0, z1 = cell->z1;
  if (ESM_switch==3) return -pi4*(z+z0)*charge*cell->scale - pi4*sum[1][j];

  double slope = -pi4*z*charge*cell->scale;
  if (ESM_switch==1) return slope - pi2*sum[0][j] - pi2*sum[1][j];

  slope = slope - pi2/z1*sum[0][j] + pi2/z1*sum[1][j] - pi4*(z1-z0)*sum[3][j]/z1;
  if (j==0) slope -= 0.5*V_ESM/z1;
  return slope;
}

/* Cubic interpolation across the periodic seam. The fit spans four
   samples on each side. Its abscissae continue through the cell edge. */
static void smooth_average(double *line[2], const double charge[2],
                           const ESM_Cell *cell, double sum[4][2])
{
  const int half_width = 4;
  if (Ngrid1<=2*half_width){
    fprintf(stderr, "ESM smoothing requires at least %d grid points along the slab normal.\n",
            2*half_width+1);
    MPI_Abort(mpi_comm_level1, EXIT_FAILURE);
    exit(EXIT_FAILURE);
  }
  const int right = Ngrid1/2-half_width, left = Ngrid1/2+half_width;
  const double length = tv[1][ESM_direction];
  const double zr = length/(double)Ngrid1*right;
  const double boundary = length/(double)Ngrid1*(left-Ngrid1);
  const double zl = boundary + length;

  for (int j=0; j<2; j++){
    const double f1 = line[j][right], f2 = line[j][left];
    const double f3 = average_slope(zr, j, charge[j], cell, sum);
    const double f4 = average_slope(boundary, j, charge[j], cell, sum);
    const double cube = (zl-zr)*(zl-zr)*(zl-zr);
    const double a0 = (f1*zl*zl*(zl-3.0*zr)+zr*(f3*zl*zl*(-zl+zr)
                      +zr*(f2*(3.0*zl-zr)+f4*zl*(-zl+zr))))/cube;
    const double a1 = (f3*zl*zl*zl+zl*(6.0*f1-6.0*f2+(f3+2.0*f4)*zl)*zr
                      -(2*f3+f4)*zl*zr*zr-f4*zr*zr*zr)/cube;
    const double a2 = (-3*f1*(zl+zr)+3.0*f2*(zl+zr)-(zl-zr)*(2*f3*zl
                      +f4*zl+f3*zr+2*f4*zr))/cube;
    const double a3 = (2.0*f1-2.0*f2+(f3+f4)*(zl-zr))/cube;
    for (int k=right; k<=left; k++){
      double z = normal_position(k);
      line[j][k] = a0+(a1+(a2+a3*z)*z)*z;
    }
  }
}

/* A CB partition contains complete lines along the first axis.
   Process the in-plane average separately after all nonzero modes. */
static void solve_line(ESM_Transform *fft, const ESM_Cell *cell, int average,
                       double gp2, double *re, double *im)
{
  double *line[] = {re, im};
  double sum[4][2] = {{0}};
  const double gp = sqrt(gp2);
  const double charge[] = {re[0], im[0]};

  if (average){
    const double z0 = cell->z0, z1 = cell->z1;
    double factor = z0*z0;
    if (ESM_switch==2 || ESM_switch==4) factor -= 2.0*z0*z1;
    else if (ESM_switch==3) factor -= 4.0*z0*z1;
    for (int j=0; j<2; j++) line[j][0] = -pi2*factor*charge[j]*cell->scale;
  }

  for (int k=average ? 1 : 0; k<Ngrid1; k++){
    double gz;
    dcomplex phase = normal_phase(k, cell->z0, &gz);
    const double g2 = gp2 + gz*gz;
    const dcomplex rho = {re[k], im[k]};
    if (average) average_terms(sum, cell->scale, rho, phase, gz, g2);
    else in_plane_terms(sum, cell, rho, phase, gp, gz, g2);
    for (int j=0; j<2; j++) line[j][k] = pi4*line[j][k]/g2*cell->scale;
  }

  transform_line(fft, re, im);
  for (int k=0; k<Ngrid1; k++){
    double z = normal_position(OpenMX_FFT_Index(k, Ngrid1));
    if (average){
      for (int j=0; j<2; j++) line[j][k] += average_correction(z, j, charge[j], cell, sum);
    }
    else in_plane_correction(line, k, z, gp, cell, sum);
  }
  if (average) smooth_average(line, charge, cell, sum);
}

double Poisson_ESM(int fft_charge_flag,
                   double *ReRhok, double *ImRhok)
{
  int numprocs, myid;
  double start, end;
  MPI_Comm_size(mpi_comm_level1,&numprocs);
  MPI_Comm_rank(mpi_comm_level1,&myid);

  ESM_Transform fft;
  fft.in = fftw_malloc(sizeof(fftw_complex)*List_YOUSO[17]);
  fft.out = fftw_malloc(sizeof(fftw_complex)*List_YOUSO[17]);

  if (myid==Host_ID){
    printf("<Poisson_ESM> Poisson's equation using FFT & ESM...\n");
    if (ESM_switch == 1) printf("<Poisson_ESM> Boundary condition = vacuum | cell | vacuum\n");
    if (ESM_switch == 2) printf("<Poisson_ESM> Boundary condition = metal| | cell | metal \n");
    if (ESM_switch == 3) printf("<Poisson_ESM> Boundary condition = vacuum | cell | metal \n");
    if (ESM_switch == 4) printf("<Poisson_ESM> Boundary condition = uniform electric field \n");
  }

  MPI_Barrier(mpi_comm_level1);
  dtime(&start);

  if (fft_charge_flag==1 || fft_charge_flag==2) FFT_Density(0,ReRhok,ImRhok);

  if (myid==Host_ID){
    printf("<Poisson_ESM> Total number of electrons = %12.9f \n",ReRhok[0]*GridVol);fflush(stdout);
  }

  /* The ideal metal surfaces lie at the slab cell boundaries. */
  const double z0 = tv[1][ESM_direction]/2.0;
  const ESM_Cell cell = {z0, z0, 1.0/((double)Ngrid1*Ngrid2*Ngrid3)};
  const size_t first = FFT_CB_Start(myid, numprocs)/Ngrid1;

  for (int offset=0; offset<My_NumGridB_CB; offset+=Ngrid1)
    shift_origin(ReRhok+offset, ImRhok+offset, z0, 0);

  fft.plan = fftw_plan_dft_1d(Ngrid1, fft.in, fft.out, FFTW_BACKWARD, FFTW_ESTIMATE);
  for (int offset=0; offset<My_NumGridB_CB; offset+=Ngrid1){
    size_t index = first + offset/Ngrid1;
    int k2 = index%Ngrid2, k3 = index/Ngrid2;
    if (k2==0 && k3==0) continue;
    double sk2 = OpenMX_FFT_Index(k2, Ngrid2);
    double sk3 = OpenMX_FFT_Index(k3, Ngrid3);
    double gx = sk2*rtv[2][iESM[2]] + sk3*rtv[3][iESM[2]];
    double gy = sk2*rtv[2][iESM[3]] + sk3*rtv[3][iESM[3]];
    solve_line(&fft, &cell, 0, gx*gx+gy*gy, ReRhok+offset, ImRhok+offset);
  }
  if (myid==Host_ID) solve_line(&fft, &cell, 1, 0.0, ReRhok, ImRhok);
  fftw_destroy_plan(fft.plan);
  fftw_cleanup();

  fft.plan = fftw_plan_dft_1d(Ngrid1, fft.in, fft.out, FFTW_FORWARD, FFTW_ESTIMATE);
  for (int offset=0; offset<My_NumGridB_CB; offset+=Ngrid1){
    transform_line(&fft, ReRhok+offset, ImRhok+offset);
    shift_origin(ReRhok+offset, ImRhok+offset, z0, 1);
  }

  /* The following inverse FFT may release FFTW global state. */
  fftw_destroy_plan(fft.plan);
  Get_Value_inReal(0,dVHart_Grid_B,dVHart_Grid_B,ReRhok,ImRhok);
  if (fft_charge_flag==2){
    for (int i=0; i<My_NumGridB_AB; i++) dVHart_Periodic_Grid_B[i] = dVHart_Grid_B[i];
  }

  fftw_free(fft.in);
  fftw_free(fft.out);
  MPI_Barrier(mpi_comm_level1);
  dtime(&end);
  return end-start;
}
