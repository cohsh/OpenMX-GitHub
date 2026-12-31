/* Independent polynomial and Coulomb limits for the radial tables. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "../source/openmx_common.h"
#include "../source/radial_interpolation.h"

static void check(const char *label, double actual, double expected)
{
  if (!(fabs(actual-expected)<=2e-12*(1.0+fabs(expected)))){
    fprintf(stderr, "%s: %.17g, expected %.17g\n", label, actual, expected);
    exit(EXIT_FAILURE);
  }
}

int main(void)
{
  enum { n = 8 };
  double x[n], r[n], y[n+2], f[n];
  int count[] = {n};
  double charge[] = {3.0}, cutoff[] = {2.0}, *mesh[] = {r}, *value[] = {f};
  Spe_Core_Charge = charge;
  Spe_VPS_RV = mesh;
  Spe_Num_Mesh_VPS = count;
  Spe_Atom_Cut1 = cutoff;
  Spe_Vna = value;
  for (int i=0; i<n; i++){
    x[i] = (i-4)*0.25;
    r[i] = exp(x[i]);
    f[i] = 1.0+2.0*r[i]*r[i];
  }
  for (int i=0; i<n+2; i++){
    double t = (i-5)*0.25;
    y[i] = 2.0+t+t*t;
  }
  const double points[] = {x[0], -0.73, 0.2, nextafter(x[n-1], 0.0), x[n-1], 1.0};
  for (size_t i=0; i<sizeof(points)/sizeof(*points); i++){
    double t = points[i], u = fmin(t, x[n-1]), radius = exp(t);
    double v = 2.0+u+u*u, slope = (1.0+2.0*u)/radius;
    check("density", KumoF(n,t,x,r,y), v);
    check("density slope", Dr_KumoF(n,t,radius,x,r,y), slope);
    if (t>=x[n-1]){
      v = 3.0/radius;
      slope = -v/radius;
    }
    check("potential", VH_AtomF(0,n,t,radius,x,r,y), v);
    check("potential slope", Dr_VH_AtomF(0,n,t,radius,x,r,y), slope);
  }

  for (int i=0; i<n; i++) y[i] = f[i];
  double t = -2.0, radius = exp(t);
  check("inner density", KumoF(n,t,x,r,y), 1.0+2.0*radius*radius);
  check("inner slope", Dr_VH_AtomF(0,n,t,radius,x,r,y), 4.0*radius);
  check("inner neutral", VNAF(0,radius), 1.0+2.0*radius*radius);
  check("neutral slope", Dr_VNAF(0,0.9), 3.6);
  check("neutral cutoff", VNAF(0,2.05), 0.0);
  check("outer endpoint", PhiF(r[n-1], f, r, n), f[n-1]);
  check("outside", PhiF(2.2, f, r, n), 0.0);
  /* A radial function continues to the nucleus as a power of its degree. */
  double *orbital[] = {x}, **degree[] = {NULL, orbital, orbital}, ***basis[] = {degree};
  Spe_PAO_RV = mesh;
  Spe_Num_Mesh_PAO = count;
  Spe_PAO_RWF = basis;
  for (int l=1; l<=2; l++){
    for (int i=0; i<n; i++) x[i] = pow(r[i], l);
    for (double s=0.0; s<2.0; s+=0.15) check("continuation", RadialF(0,l,0,s), pow(s, l));
  }
  /* For samples 0,1,4,10 the reflected interval follows (k-1)^2.
     PAOs extrapolate a cubic with slopes 2 and 4.5 at k=2 and k=3. */
  double k[] = {1,2,3,4}, q[] = {0,1,4,10};
  check("PAO inner interval", radial_momentum(4,1.25,k,q,0), -0.4296875);
  check("projector inner interval", radial_momentum(4,1.25,k,q,1), 0.0625);
  for (int projector=0; projector<=1; projector++){
    check("below mesh", radial_momentum(4,0.5,k,q,projector), 0.25);
    check("last knot", radial_momentum(4,4.0,k,q,projector), 10.0);
    check("above mesh", radial_momentum(4,4.1,k,q,projector), 0.0);
  }
  puts("Radial table checks passed.");
  return 0;
}
