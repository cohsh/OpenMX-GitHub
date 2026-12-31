#ifndef OPENMX_CPU_DISPATCH_H
#define OPENMX_CPU_DISPATCH_H

/* Generate both kernels from one implementation when the compiler and
   C library support runtime selection. Other targets use the default.
   Clone static functions only, because some compilers export the selected
   kernel under another name. */
#if defined(__x86_64__) && defined(__GLIBC__) && defined(__has_attribute)
#if __has_attribute(target_clones)
#define OPENMX_AVX2 __attribute__((target_clones("avx2","default")))
#endif
#endif
#ifndef OPENMX_AVX2
#define OPENMX_AVX2
#endif

/* Products of distant single-precision overlaps can fall below the normal
   range, where many x86 processors need far more time per operation.
   A kernel treats such values as zero and restores the mode on return. */
#ifdef __SSE__
#include <xmmintrin.h>
static inline unsigned int Flush_Subnormals(void)
{
  unsigned int mode = _mm_getcsr();
  _mm_setcsr(mode|0x8040);
  return mode;
}
static inline void Restore_Subnormals(unsigned int mode)
{
  _mm_setcsr(mode);
}
#else
static inline unsigned int Flush_Subnormals(void) { return 0; }
static inline void Restore_Subnormals(unsigned int mode) { (void)mode; }
#endif

/* Compile the inner loop with the instruction set of its caller. */
#if defined(__GNUC__) || defined(__clang__)
#define OPENMX_INLINE static inline __attribute__((always_inline))
#else
#define OPENMX_INLINE static inline
#endif

#endif
