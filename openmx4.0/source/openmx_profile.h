#ifndef OPENMX_PROFILE_H
#define OPENMX_PROFILE_H

/* Include after openmx_common.h. Each process owns its current case. */
enum ProfilePoint {
  PROFILE_START, PROFILE_INPUT, PROFILE_INIT, PROFILE_TRUNCATION, PROFILE_DFT,
  PROFILE_OUTPUT, PROFILE_POINTS
};

enum ProfileKernel {
  PROFILE_ASSEMBLE, PROFILE_OVERLAP, PROFILE_HAMILTONIAN, PROFILE_TRANSFORM,
  PROFILE_BACK_TRANSFORM, PROFILE_PACK, PROFILE_DISTRIBUTE, PROFILE_EXCHANGE,
  PROFILE_DENSITY, PROFILE_VEFF, PROFILE_VHART, PROFILE_KPATH, PROFILE_BAND_DOS,
  PROFILE_KERNELS
};

void OpenMX_ResetTimes(int allow_profile);
void OpenMX_ProfileMemory(enum ProfilePoint point);
void OpenMX_ProfileCache(size_t bytes);
double OpenMX_StartTimer(int verbose);
void OpenMX_RecordDuration(enum ProfileKernel kernel, double elapsed);
double OpenMX_StopTimer(enum ProfileKernel kernel, double start, int verbose);
void OpenMX_RecordDFT(int md, double elapsed, const double times[OPENMX_TIME_COUNT]);

#endif
