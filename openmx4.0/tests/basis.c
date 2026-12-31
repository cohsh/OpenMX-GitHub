/* Basis functions against harmonics from the complex representation and
   their gradients against central differences. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "../source/openmx_common.h"
#include "../source/basis_functions.h"
#include "../source/radial_interpolation.h"

enum { Knots = 40, Radial = 2, Degree = Supported_MaxL,
       Functions = Radial*(Degree+1)*(Degree+1) };

static double knot[Knots], table[Degree+1][Radial][Knots], weight[Functions][Radial];

static void check(const char *label, double error, double limit)
{
  if (!(error<=limit)){
    fprintf(stderr, "%s: error %.3g\n", label, error);
    exit(EXIT_FAILURE);
  }
}

/* Combine the complex harmonics with the coefficients of the integral code. */
static double real_harmonic(int l, int component, double theta, double phi)
{
  double sum = 0.0;
  for (int m=-l; m<=l; m++){
    double y[2], slope[2], azimuth[2];
    const dcomplex c = Comp2Real[l][component][l+m];
    ComplexSH(l, m, theta, phi, y, slope, azimuth);
    sum += c.r*y[0]-c.i*y[1];
  }
  return sum;
}

int main(void)
{
  int knots[] = {Knots}, degree[] = {Degree}, count[Degree+1], members[Functions];
  int *counts[] = {count}, *specified[] = {members};
  double *mesh[] = {knot}, *rows[Degree+1][Radial], **degrees[Degree+1], ***tables[] = {degrees};
  double *coefficient[Functions], values[4][Functions], up[Functions], down[Functions];
  double *chi[] = {values[0], values[1], values[2], values[3]};

  for (int i=0; i<Knots; i++) knot[i] = exp(-6.0+8.0*i/(Knots-1));
  for (int l=0, f=0; l<=Degree; l++){
    count[l] = Radial;
    degrees[l] = rows[l];
    for (int m=0; m<Radial; m++){
      rows[l][m] = table[l][m];
      for (int i=0; i<Knots; i++) table[l][m][i] = pow(knot[i], l)*exp(-(1+m)*knot[i]);
      for (int k=0; k<=2*l; k++, f++){
        members[f] = Radial;
        coefficient[f] = weight[f];
        for (int p=0; p<Radial; p++) weight[f][p] = cos(3.0*f+p);
      }
    }
  }
  List_YOUSO[24] = Radial;
  Spe_Num_Mesh_PAO = knots;
  Spe_MaxL_Basis = degree;
  Spe_Num_Basis = Spe_Num_CBasis = counts;
  Spe_Specified_Num = specified;
  Spe_PAO_RV = mesh;
  Spe_PAO_RWF = tables;
  Set_Comp2Real();

  for (int sample=0; sample<200; sample++){
    const int segment = 2+sample%(Knots-4);
    const double r = knot[segment]+0.5*(knot[segment+1]-knot[segment]), step = 1e-4*r;
    const double theta = acos(cos(1.0+7.0*sample)), phi = 11.0*sample;
    const double point[] = {r*sin(theta)*cos(phi), r*sin(theta)*sin(phi), r*cos(theta)};
    for (int contracted=0; contracted<2; contracted++){
      double **set = contracted ? coefficient : NULL;
      basis_gradients(0, set, point, chi);
      for (int l=0, f=0; l<=Degree; l++)
        for (int m=0; m<Radial; m++)
          for (int k=0; k<=2*l; k++, f++){
            double expected = 0.0;
            for (int p=0; p<Radial; p++)
              expected += (contracted ? weight[f][p] : p==m)
                         *radial_table(Knots, l, r, knot, table[l][p], 0);
            expected *= real_harmonic(l, k, theta, phi);
            check("value", fabs(chi[0][f]-expected), 1e-13);
          }
      for (int axis=0; axis<3; axis++){
        double moved[] = {point[0], point[1], point[2]};
        moved[axis] = point[axis]+step;
        basis_values(0, set, moved, up);
        moved[axis] = point[axis]-step;
        basis_values(0, set, moved, down);
        for (int f=0; f<Functions; f++)
          check("gradient", fabs(chi[axis+1][f]-(up[f]-down[f])/(2.0*step))*r, 1e-6);
      }
    }
  }

  /* The slope of a p function is finite at the nucleus. */
  const double origin[] = {0.0, 0.0, 0.0}, outside[] = {knot[Knots-1], 1.0, 0.0};
  basis_gradients(0, NULL, origin, chi);
  for (int axis=0; axis<3; axis++)
    check("nucleus", fabs(chi[axis+1][Radial+axis]-sqrt(0.75/PI)), 1e-2);
  basis_gradients(0, NULL, outside, chi);
  for (int k=0; k<4; k++)
    for (int f=0; f<Functions; f++) check("cutoff", fabs(chi[k][f]), 0.0);
  puts("Basis function checks passed.");
  return 0;
}
