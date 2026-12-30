#ifndef OPENMX_FFT_LINES_H
#define OPENMX_FFT_LINES_H

#include <fftw3.h>

typedef struct {
  int length;
  fftw_complex *in, *out;
  fftw_plan plan;
} GridLine;

/* The calling process owns the plans and performs transforms serially.
   A new grid or an explicit release invalidates the returned views. */
GridLine Grid_FFT_Line(int axis, int direction);
void Grid_FFT_Axis(int direction, int axis, double **src, double **dst);
void Free_Grid_FFT(void);
void Grid_FFT_Plane(dcomplex **rows, int n2, int n3);
void FFT2D_Poisson(double *re, double *im, double *rk, double *ik);

static inline void apply_complex_line(GridLine line, const dcomplex *src, dcomplex *dst)
{
  for (int j=0; j<line.length; j++){
    line.in[j][0] = src[j].r;
    line.in[j][1] = src[j].i;
  }
  fftw_execute(line.plan);
  for (int j=0; j<line.length; j++)
    dst[j] = (dcomplex){line.out[j][0],line.out[j][1]};
}

static inline void apply_complex_column(GridLine line, dcomplex **src, dcomplex **dst,
                                        int col, double scale)
{
  for (int j=0; j<line.length; j++){
    line.in[j][0] = src[j][col].r;
    line.in[j][1] = src[j][col].i;
  }
  fftw_execute(line.plan);
  for (int j=0; j<line.length; j++)
    dst[j][col] = (dcomplex){line.out[j][0]*scale,line.out[j][1]*scale};
}

static inline void apply_grid_line(GridLine line, const double *re, const double *im,
                                   double *dest_re, double *dest_im)
{
  for (int i=0; i<line.length; i++){
    line.in[i][0] = re[i];
    line.in[i][1] = im[i];
  }
  fftw_execute(line.plan);
  for (int i=0; i<line.length; i++){
    dest_re[i] = line.out[i][0];
    if (dest_im) dest_im[i] = line.out[i][1];
  }
}

#endif
