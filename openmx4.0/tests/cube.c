/* Compare the text of cube values with printf: special values, decade
   boundaries, both sides of rounding ties and random bit patterns. */
#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "../source/cube_text.h"

static int same(double x)
{
  char fast[CubeNumberWidth+1] = {0}, slow[40];
  cube_number(fast, x);
  snprintf(slow, sizeof(slow), "%*.3E", CubeNumberWidth, x);
  if (strlen(slow)==CubeNumberWidth && !memcmp(fast, slow, CubeNumberWidth)) return 1;
  fprintf(stderr, "%.17g: \"%s\" expected \"%s\"\n", x, fast, slow);
  return 0;
}

/* The value, its neighbors and both edges of the band handled by snprintf. */
static int around(double x)
{
  const double near[] = {
    x, nextafter(x, INFINITY), nextafter(x, -INFINITY),
    x*(1+5e-14), x*(1-5e-14), x*(1+5e-13), x*(1-5e-13), x*(1+5e-12), x*(1-5e-12)
  };
  int ok = 1;
  for (size_t i=0; i<sizeof(near)/sizeof(near[0]); i++) ok &= same(near[i]) & same(-near[i]);
  return ok;
}

static int lines(void)
{
  double a[24], b[24];
  for (int i=0; i<24; i++){
    a[i] = (i-7)*1.2345e-3;
    b[i] = 0.5/(i+1);
  }
  const CubeOperation operations[] = {CubeCopy, CubeSum, CubeDifference};
  for (int count=5; count<=12; count++){
    for (int stride=1; stride<=2; stride++){
      for (int k=0; k<3; k++){
        char fast[256], slow[256], *end = slow;
        for (int i=0; i<count; i++){
          const double x = a[i*stride], y = b[i*stride];
          end += sprintf(end, "%*.3E", CubeNumberWidth, k==0 ? x : k==1 ? x+y : x-y);
          if ((i+1)%6==0) *end++ = '\n';
        }
        if (count%6!=0) *end++ = '\n';
        const size_t bytes = end - slow;
        if (cube_line_bytes(count)!=bytes ||
            cube_line(fast, a, b, operations[k], count, stride)!=fast+bytes ||
            memcmp(fast, slow, bytes)){
          fprintf(stderr, "line of %d values, stride %d, operation %d\n", count, stride, k);
          return 0;
        }
      }
    }
  }
  return 1;
}

int main(void)
{
  int ok = 1;
  const double special[] = {
    0.0, -0.0, 1.0, 9.9995, 0.99995, 1.2345, 1000.5, 1001.5, 2.5e-7,
    1e-290, 1e290, DBL_MIN, DBL_MAX, 4.9e-324, 1e-300, 1e300,
    INFINITY, -INFINITY, NAN, -NAN
  };
  for (size_t i=0; i<sizeof(special)/sizeof(special[0]); i++) ok &= same(special[i]);

  for (int power=-291; power<=291; power++){
    const double decade = pow(10.0, power);
    ok &= around(decade) & around(9.9995*decade) & around(9.9994999*decade);
  }
  const int powers[] = {-250, -100, -23, -20, -5, -3, 0, 3, 7, 22, 23, 100, 250};
  for (size_t j=0; j<sizeof(powers)/sizeof(powers[0]); j++){
    for (int k=1000; k<10000; k+=7) ok &= around((k+0.5)*pow(10.0, powers[j]));
  }

  uint64_t state = 0x9e3779b97f4a7c15u;
  for (int i=0; i<400000; i++){
    state ^= state<<13;
    state ^= state>>7;
    state ^= state<<17;
    double x;
    memcpy(&x, &state, sizeof(x));
    /* Every second value keeps the mantissa in the range of ordinary data. */
    if (i%2) x = ldexp(frexp(x, &(int){0}), (int)(state%60) - 40);
    ok &= same(x);
  }
  if (!ok || !lines()) return 1;
  puts("Cube text checks passed");
  return 0;
}
