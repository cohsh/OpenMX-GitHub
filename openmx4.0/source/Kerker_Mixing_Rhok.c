/**********************************************************************
  Kerker_Mixing_Rhok.c:

     Kerker_Mixing_Rhok.c is a subroutine to achieve self-consistent
     field using the Kerker mixing in k-space. 

  Log of Kerker_Mixing_Rhok.c

     30/Dec/2004  Released by T.Ozaki

***********************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "openmx_common.h"
#include "mixing_grid.h"

#include "fft_grid.h"

/* Use only the transverse reciprocal vectors for transport. */
static void Kerker_Scales(int first_axis, int enabled, double ratio,
                   double *numerator, double *denominator)
{
  double shortest = 0.0;
  for (int i=first_axis; i<=3; i++){
    double length2 = rtv[i][1]*rtv[i][1] + rtv[i][2]*rtv[i][2] + rtv[i][3]*rtv[i][3];
    if (i==first_axis || length2<shortest) shortest = length2;
  }
  double g = enabled ? sqrt(shortest) : 0.0;
  double width = ratio*Kerker_factor*g;
  *numerator = Kerker_factor*Kerker_factor*g*g;
  *denominator = width*width;
}

double Grid_Total_Density(double **re, int k)
{
  return SpinP_switch==0 ? 2.0*re[0][k] : re[0][k]+re[1][k];
}

/* The transport correction uses the charge on each side of the point,
   excluding the point itself. Keep the original summation order. */
static double transport_factor(double **re, int offset, int point)
{
  double left = 0.0, right = 0.0;
  for (int i=0; i<point; i++) left += Grid_Total_Density(re, offset+i);
  for (int i=point+1; i<Ngrid1; i++) right += Grid_Total_Density(re, offset+i);
  return 4.0*fabs(left-right)*GridVol + 1.0;
}

void Grid_Kerker_Weights(Grid_History grid, double *weights, int pulay, int enabled)
{
  int rank, ranks;
  MPI_Comm_size(mpi_comm_level1, &ranks);
  MPI_Comm_rank(mpi_comm_level1, &rank);
  const int transport = grid.field==GRID_TRANSPORT;
  const size_t start = FFT_CB_Start(rank, ranks);
  const double zero = pulay && grid.field==GRID_DENSITY ? 0.5 : 1.0;
  const double ratio = !pulay && grid.field==GRID_DENSITY ? 0.2 : 0.1;
  double numerator, denominator;
  Kerker_Scales(transport ? 2 : 1, enabled, ratio, &numerator, &denominator);
  const int width = transport ? Ngrid1 : 1;
#pragma omp parallel for schedule(static)
  for (int k=0; k<My_NumGridB_CB; k+=width){
    int a, b, c;
    double g2 = FFT_CB_Norm2(start+k, &a, &b, &c);
    for (int i=0; i<width; i++){
      double w;
      if (!transport && start+k==0) w = zero;
      else if (transport && !enabled) w = (g2+numerator+0.1)/(g2+0.01);
      else {
        /* With screening disabled the Kerker filter is the identity. */
        w = numerator==0.0 ? 1.0 : (g2+numerator)/(g2+denominator);
        if (transport && start+k==0) w *= transport_factor(grid.re[0], k, i);
      }
      weights[k+i] = sqrt(w);
    }
  }
}
