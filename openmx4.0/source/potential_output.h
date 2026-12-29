#ifndef OPENMX_POTENTIAL_OUTPUT_H
#define OPENMX_POTENTIAL_OUTPUT_H

#include <math.h>
#include <stdio.h>
#include "grid_d_to_b.h"

/* The two cube writers have different headers and buffering conventions.
   Both data callbacks close the stream and merge the per-rank files. */
typedef struct {
  int rank, ranks;
  const char *extension, *scalar_mode, *spin_mode;
  char *scalar_buffer;
  void (*title)(FILE *);
  void (*data)(FILE *, char *, double *, double *, char *);
} PotentialOutput;

typedef enum { CubeHartree, CubeNeutral, CubeEffective, CubeXC } CubePotential;

static inline void output_potential(const PotentialOutput *out, CubePotential field)
{
  if (field==CubeXC) final_xc_on_b(out->rank, 1);
  const struct {
    const char *name[2];
    double **values;
  } cubes[] = {
    [CubeHartree]   = {{".vhart", NULL}, &dVHart_Grid_B},
    [CubeNeutral]   = {{".vna", NULL}, &VNA_Grid_B},
    [CubeEffective] = {{".v0", ".v1"}, Vpot_Grid_B},
    [CubeXC]        = {{".vxc0", ".vxc1"}, Vxc_Grid_B}
  };
  const int scalar = cubes[field].name[1]==NULL;
  const int channels = !scalar && SpinP_switch>=1 ? 2 : 1;
  const int digits = (int)log10(out->ranks) + 1;
  const char *mode = scalar ? out->scalar_mode : out->spin_mode;

  for (int spin=0; spin<channels; spin++){
    char path[YOUSO10], suffix[YOUSO10];
    snprintf(suffix, sizeof(suffix), "%s%s", cubes[field].name[spin], out->extension);
    int n = snprintf(path, sizeof(path), "%s%s%s_%0*i", filepath, filename,
                     suffix, digits, out->rank);
    FILE *fp = n>=0 && (size_t)n<sizeof(path) ? fopen(path, mode) : NULL;
    if (!fp){
      printf("Failure of saving the electron density\n");
      continue;
    }
    if (scalar && out->scalar_buffer) setvbuf(fp, out->scalar_buffer, _IOFBF, fp_bsize);
    if (out->rank==Host_ID) out->title(fp);
    out->data(fp, suffix, cubes[field].values[spin], NULL, NULL);
  }
}

static inline void output_additional_potentials(const PotentialOutput *out)
{
  if (ProExpn_VNA==0) output_potential(out, CubeNeutral);
  output_potential(out, CubeXC);
}

#endif
