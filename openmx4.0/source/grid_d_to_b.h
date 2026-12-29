#ifndef OPENMX_GRID_D_TO_B_H
#define OPENMX_GRID_D_TO_B_H

#include <string.h>

/* The B-to-D map in truncation.c assigns an entire n3 line to one
   owner. Its local entries pair the D indices (including the halo)
   with the original B indices. Only the interior maps back to B. */
static inline void copy_grid_d_to_b(int rank, int fields,
                                    double *const *source, double *const *target)
{
  const int count = Num_Rcv_Grid_B2D[rank];
  if (count==0) return;

  const int halo = 2;
  const int ng1 = Max_Grid_Index_D[1] - Min_Grid_Index_D[1] + 1;
  const int ng2 = Max_Grid_Index_D[2] - Min_Grid_Index_D[2] + 1;
  const int ng3 = Max_Grid_Index_D[3] - Min_Grid_Index_D[3] + 1;
  const int lines = Min_Grid_Index_D[3]==-halo && ng3-2*halo==Ngrid3 && count%ng3==0;
  const int stride = lines ? ng3 : 1;
  const int width = lines ? Ngrid3 : 1;
  const int *from = Index_Rcv_Grid_B2D[rank];
  const int *to = Index_Snd_Grid_B2D[rank];

#pragma omp parallel for schedule(static)
  for (int row=0; row<count/stride; row++){
    const int entry = row*stride + (lines ? halo : 0);
    const int dn = from[entry];
    const int plane = dn/ng3;
    const int i = plane/ng2, j = plane%ng2;
    if (i<halo || i>=ng1-halo || j<halo || j>=ng2-halo) continue;
    if (!lines && (dn%ng3<halo || dn%ng3>=ng3-halo)) continue;
    const int bn = to[entry];
    for (int field=0; field<fields; field++)
      memcpy(target[field]+bn, source[field]+dn, (size_t)width*sizeof(double));
  }
}

static inline void set_vxc_on_d(int iteration, int mode)
{
  /* Only noncollinear calculations allocate four components. */
  const int nc = SpinP_switch==3;
  Set_XC_Grid(iteration, mode, XC_switch,
              Density_Grid_D[0], Density_Grid_D[1],
              nc ? Density_Grid_D[2] : NULL, nc ? Density_Grid_D[3] : NULL,
              Vxc_Grid_D[0], Vxc_Grid_D[1],
              nc ? Vxc_Grid_D[2] : NULL, nc ? Vxc_Grid_D[3] : NULL,
              NULL, NULL);
}

static inline void copy_vxc_d_to_b(int rank)
{
  copy_grid_d_to_b(rank, SpinP_switch+1, Vxc_Grid_D, Vxc_Grid_B);
}

/* Post-SCF energy and output routines use the second-iteration XC rule. */
static inline void final_xc_on_b(int rank, int mode)
{
  set_vxc_on_d(2, mode);
  copy_vxc_d_to_b(rank);
}

#endif
