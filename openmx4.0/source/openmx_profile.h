#ifndef OPENMX_PROFILE_H
#define OPENMX_PROFILE_H

/* Include after openmx_common.h. Each process owns its current case. */
enum ProfilePoint {
  PROFILE_START, PROFILE_INPUT, PROFILE_INIT, PROFILE_TRUNCATION, PROFILE_DFT,
  PROFILE_OUTPUT, PROFILE_FORCE_START, PROFILE_FORCE_END, PROFILE_POINTS
};

#define OPENMX_FORCE_KERNELS(X) \
  X(SETUP, "Setup") \
  X(ATOMIC, "Atomic") \
  X(KINETIC, "Kinetic") \
  X(GRID, "Grid") \
  X(VNA, "VNA") \
  X(OVERLAP, "Overlap") \
  X(NONLOCAL, "Nonlocal") \
  X(COREHOLE, "CoreHole") \
  X(VNA_PREPARE, "VNA_Prepare") \
  X(VNA_REMOTE, "VNA_Remote") \
  X(VNA_LOCAL, "VNA_Local") \
  X(VNA_EXCHANGE, "VNA_Exchange") \
  X(VNA_CENTER, "VNA_Center") \
  X(BARRIER, "Barrier")

enum ProfileKernel {
  PROFILE_ASSEMBLE, PROFILE_OVERLAP, PROFILE_HAMILTONIAN, PROFILE_TRANSFORM,
  PROFILE_BACK_TRANSFORM, PROFILE_PACK, PROFILE_DISTRIBUTE, PROFILE_EXCHANGE,
  PROFILE_DENSITY, PROFILE_VEFF, PROFILE_VHART, PROFILE_KPATH, PROFILE_BAND_DOS,
#define FORCE_INDEX(key, label) PROFILE_FORCE_##key,
  OPENMX_FORCE_KERNELS(FORCE_INDEX)
#undef FORCE_INDEX
  PROFILE_BAND_DENSITY, PROFILE_KERNELS
};

void OpenMX_ResetTimes(int allow_profile);
void OpenMX_ProfileMemory(enum ProfilePoint point);
void OpenMX_ProfileCache(size_t bytes);
double OpenMX_StartTimer(int verbose);
void OpenMX_RecordDuration(enum ProfileKernel kernel, double elapsed);
double OpenMX_StopTimer(enum ProfileKernel kernel, double start, int verbose);
void OpenMX_RecordDFT(int md, double elapsed, const double times[OPENMX_TIME_COUNT]);

#endif
