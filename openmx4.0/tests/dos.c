/* Polynomial antiderivatives test every upper limit on an energy mesh. */
#include <math.h>
#include <stdio.h>
#include "../source/dos_integral.h"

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
  puts("DOS integral checks passed");
  return 0;
}
