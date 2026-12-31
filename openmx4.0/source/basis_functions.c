/* Atomic basis functions as a radial table times a real spherical harmonic. */
#include <stdio.h>
#include <math.h>
#include "openmx_common.h"
#include "basis_functions.h"
#include "radial_interpolation.h"

enum { Harmonics = 2*Supported_MaxL+1 };

/* Normalization of the derivatives of the Legendre polynomials. */
static const double HarmonicNorm[Supported_MaxL+1][Supported_MaxL+1] = {
  {0.28209479177387814},
  {0.4886025119029199, 0.4886025119029199},
  {0.6307831305050401, 0.3641828101973597, 0.18209140509867985},
  {0.7463526651802308, 0.3046971996429772, 0.09635371475468514,
   0.0393362393284429},
  {0.8462843753216345, 0.26761861742291565, 0.063078313050504,
   0.016858388283618388, 0.005960340337611202}
};

/* Azimuthal order of each component, negative for a sine. */
static const signed char HarmonicOrder[Supported_MaxL+1][Harmonics] = {
  {0}, {1,-1,0}, {0,2,-2,1,-1}, {0,1,-1,2,-2,3,-3}, {0,1,-1,2,-2,3,-3,4,-4}
};

/* Polynomials of a unit vector shared by the harmonics up to one degree:
   the m-th derivative of each Legendre polynomial and the real and
   imaginary parts of (x+iy)^m. */
struct direction {
  double unit[3], legendre[Supported_MaxL+1][Supported_MaxL+2];
  double cosine[Supported_MaxL+1], sine[Supported_MaxL+1];
};

/* Return the distance. The value and the gradient of a basis function at the
   nucleus do not depend on the direction, so take one close to it. */
static double set_direction(struct direction *d, int degree, const double point[3])
{
  double r = sqrt(point[0]*point[0]+point[1]*point[1]+point[2]*point[2]);
  const int center = r<1e-13;
  if (center) r = 1e-13;
  for (int k=0; k<3; k++) d->unit[k] = center ? sqrt(1.0/3.0) : point[k]/r;
  const double x = d->unit[0], y = d->unit[1], z = d->unit[2];
  d->cosine[0] = 1.0;
  d->sine[0] = 0.0;
  for (int m=1; m<=degree; m++){
    d->cosine[m] = x*d->cosine[m-1] - y*d->sine[m-1];
    d->sine[m] = x*d->sine[m-1] + y*d->cosine[m-1];
  }
  for (int l=0; l<=degree; l++){
    double *p = d->legendre[l];
    p[l+1] = 0.0;
    p[l] = l==0 ? 1.0 : (2*l-1)*d->legendre[l-1][l-1];
    if (l>0) p[l-1] = z*p[l];
    for (int m=0; m<l-1; m++)
      p[m] = ((2*l-1)*z*d->legendre[l-1][m] - (l+m-1)*d->legendre[l-2][m])/(l-m);
  }
  return r;
}

/* Values of the harmonics of degree l and, on request, their gradients on the
   unit sphere. */
static void set_harmonics(const struct direction *d, int l, int gradient,
                          double harmonic[Harmonics][4])
{
  for (int i=0; i<=2*l; i++){
    const int order = HarmonicOrder[l][i], m = order<0 ? -order : order;
    const double norm = HarmonicNorm[l][m], p = norm*d->legendre[l][m];
    const double *same = order<0 ? d->sine : d->cosine;
    const double *other = order<0 ? d->cosine : d->sine;
    harmonic[i][0] = p*same[m];
    if (!gradient) continue;
    double g[3] = {0.0, 0.0, norm*d->legendre[l][m+1]*same[m]};
    if (m>0){
      g[0] = m*p*same[m-1];
      g[1] = (order<0 ? m : -m)*p*other[m-1];
    }
    const double radial = g[0]*d->unit[0]+g[1]*d->unit[1]+g[2]*d->unit[2];
    for (int k=0; k<3; k++) harmonic[i][k+1] = g[k]-radial*d->unit[k];
  }
}

static void evaluate(int species, double **contraction, const double point[3],
                     double *chi, double **slopes)
{
  const int n = Spe_Num_Mesh_PAO[species], degree = Spe_MaxL_Basis[species];
  const double *mesh = Spe_PAO_RV[species];
  struct direction direction;
  struct radial_stencil stencil;
  double value[List_YOUSO[24]], slope[List_YOUSO[24]];
  const double r = set_direction(&direction, degree, point);

  for (int l=0, i=0; l<=degree; l++){
    const int primitives = Spe_Num_Basis[species][l];
    const int functions = contraction ? Spe_Num_CBasis[species][l] : primitives;
    double harmonic[Harmonics][4];

    if (mesh[n-1]<r){
      for (int end=i+functions*(2*l+1); i<end; i++){
        chi[i] = 0.0;
        if (slopes) slopes[1][i] = slopes[2][i] = slopes[3][i] = 0.0;
      }
      continue;
    }

    /* Only the continuation toward the nucleus depends on the degree. */
    if (l==0 || r<mesh[0]) table_stencil(&stencil, n, l, r, mesh);
    for (int mul=0; mul<primitives; mul++){
      const double *table = Spe_PAO_RWF[species][l][mul];
      value[mul] = radial_sum(&stencil, table, 0);
      slope[mul] = slopes ? radial_sum(&stencil, table, 1) : 0.0;
    }
    set_harmonics(&direction, l, slopes!=NULL, harmonic);

    for (int mul=0; mul<functions; mul++){
      for (int m=0; m<=2*l; m++, i++){
        double f = value[mul], df = slope[mul];
        if (contraction){
          f = df = 0.0;
          for (int p=0; p<Spe_Specified_Num[species][i]; p++){
            f += contraction[i][p]*value[p];
            df += contraction[i][p]*slope[p];
          }
        }
        chi[i] = f*harmonic[m][0];
        if (slopes)
          for (int k=0; k<3; k++)
            slopes[k+1][i] = df*harmonic[m][0]*direction.unit[k] + f/r*harmonic[m][k+1];
      }
    }
  }
}

void basis_values(int species, double **contraction, const double point[3],
                  double *chi)
{
  evaluate(species, contraction, point, chi, NULL);
}

void basis_gradients(int species, double **contraction, const double point[3],
                     double **chi)
{
  evaluate(species, contraction, point, chi[0], chi);
}

void real_harmonics(int degree, const double point[3], double *values)
{
  struct direction direction;
  double harmonic[Harmonics][4];
  set_direction(&direction, degree, point);
  for (int l=0; l<=degree; l++){
    set_harmonics(&direction, l, 0, harmonic);
    for (int i=0; i<=2*l; i++) *values++ = harmonic[i][0];
  }
}
