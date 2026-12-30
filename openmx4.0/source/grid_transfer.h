#ifndef OPENMX_GRID_TRANSFER_H
#define OPENMX_GRID_TRANSFER_H

#include <stddef.h>

/* The density and Fourier maps are rebuilt with the grid. Each destination
   has one owner, including individual copies in the periodic halo. */
typedef struct {
  int peers;
  const int *ids, *counts, *offsets;
  int *const *indices;
} GridRoute;

typedef struct {
  GridRoute send, receive;
  int points;
} GridMap;

/* Keep the original memory labels but report only off-rank payloads. */
typedef struct {
  char *send, *receive;
  size_t bytes, requests;
} GridMemory;

void Grid_Transfer(GridMap map, int fields, double *const *source,
                   double *const *target, GridMemory *memory);

#endif
