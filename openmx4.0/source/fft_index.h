#ifndef OPENMX_FFT_INDEX_H
#define OPENMX_FFT_INDEX_H

/* Map 0 <= k < n to a signed FFT index. Odd grids have both signs of
   the highest frequency. Even grids use the negative Nyquist index. */
static inline int OpenMX_FFT_Index(int k, int n)
{
  return k <= (n - 1)/2 ? k : k - n;
}

#endif
