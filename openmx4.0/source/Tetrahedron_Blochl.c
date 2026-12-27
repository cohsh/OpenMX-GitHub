/*
  Improved analytical tetrahedron method
  Bloechl, Jepsen and Andersen, Phys. Rev. B 49, 16223 (1994).
  The sorted vertex energies define three polynomial intervals.
*/

void OrderE(double *e, double *a, int n)
{
  for (int i=0; i<n-1; i++){
    for (int j=i+1; j<n; j++){
      if (e[j]<e[i]){
        double t = e[j];
        e[j] = e[i];
        e[i] = t;
        if (a){
          t = a[j];
          a[j] = a[i];
          a[i] = t;
        }
      }
    }
  }
}

void OrderE0(double *e, int n)
{
  OrderE(e, 0, n);
}

/* Use a nonempty adjacent interval at each knot, including repeated
   energies. A completely flat tetrahedron has only a delta contribution,
   outside the continuous density evaluated here. */
static double spectrum(const double *t, const double *a, double x)
{
  if (x<t[0] || x>t[3] || t[0]==t[3]) return 0.0;
  double width = t[3]-t[0];
  if ((x<=t[1] && t[0]<t[1]) || (x>=t[2] && t[2]<t[3])){
    /* Reflect the upper interval so both end pieces use the same rule. */
    int i = x<=t[1] && t[0]<t[1] ? 0 : 3;
    int step = i==0 ? 1 : -1;
    double d = x-t[i];
    double u = d/(t[i+step]-t[i]);
    double v = d/(t[i+2*step]-t[i]);
    double dos = 3.0*u*v/width;
    if (!a) return dos;
    double w = d/(t[i+3*step]-t[i]);
    return dos*(a[i] + (u*(a[i+step]-a[i]) + v*(a[i+2*step]-a[i])
                         + w*(a[i+3*step]-a[i]))/3.0);
  }

  /* Evaluate the middle quadratic in Bernstein form to avoid cancellation
     near the upper knot. The projection interpolates the two end values. */
  double u = (t[2]-x)/(t[2]-t[1]);
  double v = (x-t[1])/(t[2]-t[1]);
  double left = (t[1]-t[0])/(t[2]-t[0]);
  double right = (t[3]-t[2])/(t[3]-t[1]);
  double dos = 3.0*(u*u*left + 2.0*u*v + v*v*right)/width;
  if (!a) return dos;
  double low = a[0] + ((a[1]-a[0]) + left*(a[2]-a[0])
                        + (t[1]-t[0])/width*(a[3]-a[0]))/3.0;
  double high = a[3] - ((a[3]-a[2]) + right*(a[3]-a[1])
                         + (t[3]-t[2])/width*(a[3]-a[0]))/3.0;
  return dos*(u*low + v*high);
}

void ATM_Dos(double *et, double *e, double *dos)
{
  *dos = spectrum(et, 0, *e);
}

void ATM_Spectrum(double *et, double *at, double *e, double *result)
{
  *result = spectrum(et, at, *e);
}
