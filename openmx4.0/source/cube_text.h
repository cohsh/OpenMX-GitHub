#ifndef OPENMX_CUBE_TEXT_H
#define OPENMX_CUBE_TEXT_H

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Text of volumetric data in cube files: every value takes the 13 characters
   of the printf conversion "%*.3E" at that width, and a newline follows every
   sixth value and the last value of a line along the third axis. */
enum { CubeNumberWidth = 13 };

typedef enum { CubeCopy, CubeSum, CubeDifference } CubeOperation;

/* Write x exactly as that conversion does, without a terminating zero.
   The four digits come from the value scaled by a power of ten.  The scaling
   uses two multiplications, one of them by an exact factor, so its relative
   error stays below 4e-16 and the scaled value below 10000 is known to 4e-12.
   The nearest integer is then the correctly rounded result unless the scaled
   value lies within 1e-9 of a tie.  Those values and the ones outside the
   table are formatted by snprintf. */
static inline void cube_number(char *out, double x)
{
  static const double small[16] = {
    1e0, 1e1, 1e2, 1e3, 1e4, 1e5, 1e6, 1e7,
    1e8, 1e9, 1e10, 1e11, 1e12, 1e13, 1e14, 1e15
  };
  static const double large[37] = {
    1e-288, 1e-272, 1e-256, 1e-240, 1e-224, 1e-208, 1e-192, 1e-176, 1e-160,
    1e-144, 1e-128, 1e-112, 1e-96, 1e-80, 1e-64, 1e-48, 1e-32, 1e-16, 1e0,
    1e16, 1e32, 1e48, 1e64, 1e80, 1e96, 1e112, 1e128, 1e144, 1e160,
    1e176, 1e192, 1e208, 1e224, 1e240, 1e256, 1e272, 1e288
  };
  const double a = fabs(x);

  if (a==0.0){
    memcpy(out, signbit(x) ? "   -0.000E+00" : "    0.000E+00", CubeNumberWidth);
    return;
  }
  if (a>=1e-290 && a<=1e290){
    uint64_t bits;
    memcpy(&bits, &a, sizeof(bits));
    /* The decimal exponent e is this estimate or the next integer, and
       10^(3-e) = 10^(scale mod 16) * 10^(16*(scale/16-18)) with scale = 291-e. */
    int e = (int)floor(((int)(bits>>52) - 1023)*0.30102999566398120);
    double m = a*small[(291-e) % 16]*large[(291-e)/16];
    if (m>=10000.0){
      e++;
      m = a*small[(291-e) % 16]*large[(291-e)/16];
    }
    int digits = (int)m;
    const double rest = m - digits;
    if (m>=999.5 && m<10000.5 && fabs(rest-0.5)>=1e-9){
      if (rest>0.5) digits++;
      if (digits==10000){
        digits = 1000;
        e++;
      }
      unsigned power = e<0 ? -e : e;
      char *p = out + CubeNumberWidth;
      *--p = '0' + power % 10;
      power /= 10;
      *--p = '0' + power % 10;
      power /= 10;
      if (power) *--p = '0' + power;
      *--p = e<0 ? '-' : '+';
      *--p = 'E';
      for (int i=0; i<3; i++, digits /= 10) *--p = '0' + digits % 10;
      *--p = '.';
      *--p = '0' + digits;
      if (x<0.0) *--p = '-';
      while (p>out) *--p = ' ';
      return;
    }
  }
  char text[40];
  snprintf(text, sizeof(text), "%*.3E", CubeNumberWidth, x);
  memcpy(out, text, CubeNumberWidth);
}

static inline size_t cube_line_bytes(int count)
{
  return (size_t)CubeNumberWidth*count + count/6 + (count % 6 != 0);
}

/* Write one line of count values, taken every stride elements of a and
   combined with b when operation is not CubeCopy.  Return the end. */
static inline char *cube_line(char *out, const double *a, const double *b,
                              CubeOperation operation, int count, int stride)
{
  for (int i=0; i<count; i++){
    const double value = operation==CubeSum ? a[i*stride] + b[i*stride]
                       : operation==CubeDifference ? a[i*stride] - b[i*stride]
                       : a[i*stride];
    cube_number(out, value);
    out += CubeNumberWidth;
    if ((i+1) % 6 == 0) *out++ = '\n';
  }
  if (count % 6 != 0) *out++ = '\n';
  return out;
}

/* Write lines of count values each to a stream. */
static inline void cube_print(FILE *fp, const double *a, const double *b,
                              CubeOperation operation, long lines, int count, int stride)
{
  char *text = malloc(cube_line_bytes(count));

  for (long line=0; line<lines; line++){
    const long first = line*count*stride;
    const char *end = cube_line(text, a+first, b ? b+first : NULL, operation, count, stride);
    fwrite(text, 1, end-text, fp);
  }
  free(text);
}

#endif
