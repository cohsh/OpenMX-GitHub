#ifndef OPENMX_GRID_DEVICE_H
#define OPENMX_GRID_DEVICE_H

#ifdef OPENMX_CUDA_GRID

/* One entry for each directed overlap. Offsets count elements, not bytes. */
enum { GridChunk = 1024 };
typedef struct {
  int atom, neighbor, rows, cols;
  int center, left, right, first, points, matrix;
  int tile, tiles, partial;
} GridPair;

typedef struct {
  GridPair *pairs;
  int *owner, *left, *right, *potential_index;
  float *values;
  double *field, *matrix, *partial;
} GridDevice;

#ifdef __cplusplus
extern "C" {
#endif
int grid_quadrature(GridDevice grid, int tiles, int pairs, double volume);
int grid_contract(GridDevice grid, int first_tile, int tiles);
#ifdef __cplusplus
}
#endif

int grid_device_potential(double *****matrix);
int grid_device_density(double *****matrix, double *density);
void grid_device_release(void);

#endif
#endif
