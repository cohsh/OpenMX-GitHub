#ifndef OPENMX_RUN_H
#define OPENMX_RUN_H

#include "mpi.h"

/* The caller owns the communicator and the MPI lifetime. */
void OpenMX_UseCommunicator(MPI_Comm comm);
int OpenMX_SetThreads(int count);
void OpenMX_PrintBanner(void);
int OpenMX_Run(int argc, char *argv[], double start);

struct OpenMX_TestFiles;
int OpenMX_RunCase(int argc, char *argv[], double start, struct OpenMX_TestFiles *files);
int OpenMX_PrepareTest(struct OpenMX_TestFiles *files);

/* Zero means an ordinary calculation, a negative value an invalid request. */
int OpenMX_TestCommand(int argc, char *argv[]);
int OpenMX_ConsistencyFlag(const char *value);
void OpenMX_SetForceTerms(int flag);
void OpenMX_WriteConsistency(int stress, const char *input, double step,
                             const double *analytic, const double *numerical);
void OpenMX_RunSuite(char *mode, int argc, char *argv[], int generate);
int OpenMX_SaveReference(const char *source, const char *target);

#endif
