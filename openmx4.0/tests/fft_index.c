/* Check signed FFT bins against the allowed integer modes on a periodic grid. */
#include <limits.h>
#include <stdio.h>
#include "../source/fft_index.h"

int main(void)
{
  int n, mode;
  for (n = 1; n <= 512; ++n) {
    /* Enumerate modes in frequency order, including the negative Nyquist mode. */
    for (mode = -(n/2); mode < n - n/2; ++mode) {
      int bin = (mode + n) % n;
      int actual = OpenMX_FFT_Index(bin, n);
      if (actual != mode) {
        fprintf(stderr, "n=%d bin=%d expected=%d actual=%d\n", n, bin, mode, actual);
        return 1;
      }
    }
  }
  if (OpenMX_FFT_Index(INT_MAX/2, INT_MAX) != INT_MAX/2 ||
      OpenMX_FFT_Index(INT_MAX-1, INT_MAX) != -1) return 1;
  return 0;
}
