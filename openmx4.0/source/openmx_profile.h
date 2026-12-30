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

#define OPENMX_SCF_KERNELS(X) \
  X(HAMILTONIAN_ENTRY, "Hamiltonian_Entry") \
  X(HAMILTONIAN_SETUP, "Hamiltonian_Setup") \
  X(HAMILTONIAN_POTENTIAL, "Hamiltonian_Potential") \
  X(HAMILTONIAN_INTEGRATE, "Hamiltonian_Integrate") \
  X(HAMILTONIAN_EXIT, "Hamiltonian_Exit") \
  X(POTENTIAL_XC, "Potential_XC") \
  X(POTENTIAL_MAP, "Potential_Map") \
  X(POTENTIAL_FIELDS, "Potential_Fields") \
  X(POTENTIAL_COMBINE, "Potential_Combine") \
  X(POTENTIAL_TRANSFER, "Potential_Transfer") \
  X(XC_WORKSPACE, "XC_Workspace") \
  X(XC_GRADIENT, "XC_Gradient") \
  X(XC_FUNCTIONAL, "XC_Functional") \
  X(XC_DIVERGENCE, "XC_Divergence") \
  X(XC_RELEASE, "XC_Release") \
  X(MIX_WEIGHTS, "Mix_Weights") \
  X(MIX_RESIDUAL, "Mix_Residual") \
  X(MIX_PULAY, "Mix_Pulay") \
  X(MIX_UPDATE, "Mix_Update") \
  X(MIX_ADVANCE, "Mix_Advance") \
  X(MIX_INVERSE, "Mix_Inverse") \
  X(MIX_OUTPUT, "Mix_Output") \
  X(DC_EXCHANGE, "DC_Exchange") \
  X(DC_CLUSTERS, "DC_Clusters") \
  X(DC_WEIGHTS, "DC_Weights") \
  X(DC_OCCUPATIONS, "DC_Occupations") \
  X(DC_DENSITY, "DC_Density") \
  X(DC_DOS, "DC_DOS") \
  X(DC_BASIS, "DC_Basis") \
  X(DC_ASSEMBLE, "DC_Assemble") \
  X(DC_PROJECT, "DC_Project") \
  X(DC_EIGENSOLVE, "DC_Eigensolve") \
  X(DC_BACKTRANSFORM, "DC_BackTransform") \
  X(DC_STORE, "DC_Store")

enum ProfileKernel {
  PROFILE_ASSEMBLE, PROFILE_OVERLAP, PROFILE_HAMILTONIAN, PROFILE_TRANSFORM,
  PROFILE_BACK_TRANSFORM, PROFILE_PACK, PROFILE_DISTRIBUTE, PROFILE_EXCHANGE,
  PROFILE_DENSITY, PROFILE_VEFF, PROFILE_VHART, PROFILE_KPATH, PROFILE_BAND_DOS,
#define FORCE_INDEX(key, label) PROFILE_FORCE_##key,
  OPENMX_FORCE_KERNELS(FORCE_INDEX)
#undef FORCE_INDEX
  PROFILE_BAND_DENSITY,
#define SCF_INDEX(key, label) PROFILE_##key,
  OPENMX_SCF_KERNELS(SCF_INDEX)
#undef SCF_INDEX
  PROFILE_KERNELS
};

void OpenMX_ResetTimes(int allow_profile);
int OpenMX_ProfileEnabled(void);
void OpenMX_ProfileMemory(enum ProfilePoint point);
void OpenMX_ProfileCache(size_t bytes);
double OpenMX_StartTimer(int verbose);
void OpenMX_RecordDuration(enum ProfileKernel kernel, double elapsed);
double OpenMX_StopTimer(enum ProfileKernel kernel, double start, int verbose);
void OpenMX_ProfileBarrier(enum ProfileKernel kernel);
void OpenMX_RecordDFT(int md, double elapsed, const double times[OPENMX_TIME_COUNT]);

#endif
