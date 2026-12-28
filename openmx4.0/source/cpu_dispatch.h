#ifndef OPENMX_CPU_DISPATCH_H
#define OPENMX_CPU_DISPATCH_H

/* Generate both kernels from one implementation when the compiler and
   C library support runtime selection. Other targets use the default. */
#if defined(__x86_64__) && defined(__GLIBC__) && defined(__has_attribute)
#if __has_attribute(target_clones)
#define OPENMX_AVX2 __attribute__((target_clones("avx2","default")))
#endif
#endif
#ifndef OPENMX_AVX2
#define OPENMX_AVX2
#endif

/* Compile the inner loop with the instruction set of its caller. */
#if defined(__GNUC__) || defined(__clang__)
#define OPENMX_INLINE static inline __attribute__((always_inline))
#else
#define OPENMX_INLINE static inline
#endif

#endif
