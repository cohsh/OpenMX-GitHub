#ifndef OPENMX_ATOM_GRID_H
#define OPENMX_ATOM_GRID_H

/* Components are contiguous, each in local atom and then point order.
   The exchange preserves that order within each source rank. */
typedef struct {
  int fields, ranks;
  double *data;
  double **atom[4];
  double **received;
} AtomGrid;

void atom_grid_init(AtomGrid *grid, int fields, char *memory_label);
void atom_grid_exchange(AtomGrid *grid);
void atom_grid_sum(AtomGrid *grid, double **target, int all_images);
void atom_grid_free(AtomGrid *grid);
void atom_grid_distribute_density(void);

/* Contract the density matrix of each field at the points of the atoms. */
void atom_grid_density(AtomGrid *grid, int contracted, double *****cdm);

enum AtomGridField { AtomicDensity, NeutralPotential };
void atom_grid_sample(AtomGrid *grid, enum AtomGridField field);

/* Displacement from the central atom to the selected periodic image
   of a grid point. Grid coordinates use one-based Cartesian indices. */
static inline void atom_grid_displacement(int atom, int point, double delta[3])
{
  int center = M2G[atom], cell = CellListAtom[atom][point];
  double xyz[4];
  Get_Grid_XYZ(GridListAtom[atom][point],xyz);
  for (int k=0; k<3; k++)
    delta[k] = xyz[k+1]+atv[cell][k+1]-Gxyz[center][k+1];
}

/* The transport density excludes images along the first lattice vector. */
static inline int density_image(int cell)
{
  return Solver!=4 || atv_ijk[cell][1]==0;
}

#endif
