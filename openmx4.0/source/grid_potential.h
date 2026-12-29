#ifndef OPENMX_GRID_POTENTIAL_H
#define OPENMX_GRID_POTENTIAL_H

/* The Hamiltonian uses partition B, while derivatives use the exchanged
   partition C. Apply the scalar terms only to the spin diagonal. */
static inline double grid_potential(int spin, int point,
                                    const double *hartree, const double *xc,
                                    const double *neutral, const double *field)
{
  double value = F_Vxc_flag*xc[point];
  if (spin<2){
    value = F_dVHart_flag*hartree[point] + value;
    if (ProExpn_VNA==0) value += F_VNA_flag*neutral[point];
    if (E_Field_switch==1) value += F_VEF_flag*field[point];
  }
  return value;
}

#endif
