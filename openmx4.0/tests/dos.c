/* Polynomial antiderivatives test every upper limit on an energy mesh. */
#include <math.h>
#include <stdio.h>
#include "../source/dos_integral.h"

void ATM_Dos(double *, double *, double *);
void ATM_Spectrum(double *, double *, double *, double *);
void OrderE(double *, double *, int);

static int check_tetrahedron(double *t, double x, double expected)
{
  double dos = NAN, constant = NAN, linear = NAN;
  double ones[] = {1, 1, 1, 1};
  ATM_Dos(t, &x, &dos);
  ATM_Spectrum(t, ones, &x, &constant);
  ATM_Spectrum(t, t, &x, &linear);
  return fabs(dos-expected)<1e-13 && fabs(constant-dos)<1e-13
      && fabs(linear-dos*x)<1e-13;
}

int main(void)
{
  const double step = 0.125;
  double density[37], area[37];
  for (int degree=0; degree<=3; degree++){
    for (int i=0; i<37; i++) density[i] = degree ? pow(i*step, degree) : 1.0;
    if (!OpenMX_DOS_Integral(37, step, density, area)) return 1;
    for (int i=0; i<37; i++){
      double expected = pow(i*step, degree+1)/(degree+1);
      if (i==1 && degree>=2) expected = step*density[1]/2.0;
      if (degree==3 && (i%2)==1 && i>1) continue;
      if (fabs(area[i]-expected)>1e-13*(1.0+expected)){
        fprintf(stderr, "DOS integral failed at degree %d, sample %d\n", degree, i);
        return 1;
      }
    }
  }

  density[0] = 2.0;
  if (!OpenMX_DOS_Integral(1, step, density, area) || area[0]!=0.0) return 1;
  density[1] = NAN;
  if (OpenMX_DOS_Integral(2, step, density, area)
      || OpenMX_DOS_Integral(0, step, density, area)
      || OpenMX_DOS_Integral(1, 0.0, density, area)
      || OpenMX_DOS_Integral(1, INFINITY, density, area)) return 1;
  /* For vertices 0,1,2,3 the density is the convolution of three
     unit-width rectangles. Test both knots and all three intervals. */
  double vertices[] = {2, 0, 3, 1}, weights[] = {4, 0, 9, 1};
  OrderE(vertices, weights, 4);
  for (int i=0; i<4; i++) if (vertices[i]!=i || weights[i]!=i*i) return 1;
  double exact[] = {0, 0.125, 0.5, 0.75, 0.5, 0.125, 0};
  for (int i=0; i<7; i++)
    if (!check_tetrahedron(vertices, i*0.5, exact[i])) return 1;

  double repeated[] = {0, 1, 1, 2}, pair[] = {0, 0, 1, 1};
  double lower[] = {0, 0, 0, 2}, upper[] = {0, 2, 2, 2};
  double flat[] = {1, 1, 1, 1};
  if (!check_tetrahedron(repeated, 1, 1.5) || !check_tetrahedron(pair, 0.5, 1.5)
      || !check_tetrahedron(lower, 0, 1.5) || !check_tetrahedron(upper, 2, 1.5)
      || !check_tetrahedron(flat, 1, 0)) return 1;
  puts("DOS integral and tetrahedron checks passed");
  return 0;
}
