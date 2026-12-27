#ifndef OPENMX_PROFILE_H
#define OPENMX_PROFILE_H

/* Include after openmx_common.h. Each process owns its current case. */
void OpenMX_ResetTimes(void);
void OpenMX_RecordDFT(int md, double elapsed, const double times[OPENMX_TIME_COUNT]);

#endif
