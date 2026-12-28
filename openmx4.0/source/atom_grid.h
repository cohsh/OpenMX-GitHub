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

/* The transport density excludes images along the first lattice vector. */
static inline int density_image(int cell)
{
  return Solver!=4 || atv_ijk[cell][1]==0;
}

#endif
