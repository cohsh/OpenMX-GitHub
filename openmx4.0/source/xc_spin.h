#ifndef OPENMX_XC_SPIN_H
#define OPENMX_XC_SPIN_H

/* In the charge-only cFLL and cAMF schemes, S. Ryee's DFT+U treatment
   retains the input spin polarization for the first SCF step. */
static inline int XC_Average_Spin(int iteration)
{
  return iteration>1 && (dc_Type==3 || dc_Type==4);
}

static inline double PW_Polarization(double zeta, int average_spin)
{
  if (average_spin) return 0.0;
  if (zeta>0.99) return 0.99;
  if (zeta< -1.0) return -0.99;
  return zeta;
}

#endif
