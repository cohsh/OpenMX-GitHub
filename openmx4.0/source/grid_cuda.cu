#include <cuda_runtime.h>
#include "grid_device.h"

/* Form partial matrix elements in disjoint chunks. All threads, including
   the inactive edge of an orbital tile, participate in the shared loads. */
enum { Width = 16, Threads = Width*Width };

static __global__ void integrate(GridDevice grid, double volume)
{
  __shared__ double left[Width][Width], right[Width][Width];
  const GridPair pair = grid.pairs[grid.owner[blockIdx.x]];
  const int part = blockIdx.x-pair.tile;
  const int begin = part*GridChunk;
  const int count = min(GridChunk, pair.points-begin);
  const int x = threadIdx.x%Width, y = threadIdx.x/Width;
  for (int row=0; row<pair.rows; row+=Width){
    for (int col=0; col<pair.cols; col+=Width){
      double sum = 0.0;
      for (int base=0; base<count; base+=Width){
        const int n = min(Width, count-base);
        if (y<n){
          const int index = pair.first+begin+base+y;
          const int a = grid.left[index], b = grid.right[index];
          if (row+x<pair.rows){
            const double v = grid.field[grid.potential_index[pair.center+a]];
            left[y][x] = (volume*v)*grid.values[pair.left+a*pair.rows+row+x];
          }
          if (col+x<pair.cols)
            right[y][x] = grid.values[pair.right+b*pair.cols+col+x];
        }
        __syncthreads();
        if (row+y<pair.rows && col+x<pair.cols){
          for (int k=0; k<n; k++) sum += left[k][y]*right[k][x];
        }
        __syncthreads();
      }
      if (row+y<pair.rows && col+x<pair.cols)
        grid.partial[pair.partial+(part*pair.rows+row+y)*pair.cols+col+x] = sum;
    }
  }
}

static __global__ void reduce_potential(GridDevice grid)
{
  const GridPair pair = grid.pairs[blockIdx.x];
  const int size = pair.rows*pair.cols;
  for (int i=threadIdx.x; i<size; i+=Threads){
    double sum = 0.0;
    for (int t=0; t<pair.tiles; t++) sum += grid.partial[pair.partial+t*size+i];
    grid.matrix[pair.matrix+i] = sum;
  }
}

extern "C" int grid_quadrature(GridDevice grid, int tiles, int pairs, double volume)
{
  integrate<<<tiles,Threads>>>(grid,volume);
  if (cudaGetLastError()!=cudaSuccess) return 0;
  reduce_potential<<<pairs,Threads>>>(grid);
  return cudaGetLastError()==cudaSuccess;
}

/* Each launch handles one neighbor index for all centers. Inside that
   group each point has a single writer. Stream order fixes the sum. */
static __global__ void contract_density(GridDevice grid, int first)
{
  const int tile = first+blockIdx.x;
  const GridPair pair = grid.pairs[grid.owner[tile]];
  const int begin = (tile-pair.tile)*GridChunk;
  const int count = min(GridChunk, pair.points-begin);
  for (int k=threadIdx.x; k<count; k+=Threads){
    const int index = pair.first+begin+k;
    const int a = grid.left[index], b = grid.right[index];
    const float *left = grid.values+pair.left+a*pair.rows;
    const float *right = grid.values+pair.right+b*pair.cols;
    double sum = 0.0;
    for (int i=0; i<pair.rows; i++){
      double row = 0.0;
      const double *coeff = grid.matrix+pair.matrix+i*pair.cols;
      for (int j=0; j<pair.cols; j++) row += right[j]*coeff[j];
      sum += left[i]*row;
    }
    grid.field[pair.center+a] += sum;
  }
}

extern "C" int grid_contract(GridDevice grid, int first_tile, int tiles)
{
  contract_density<<<tiles,Threads>>>(grid,first_tile);
  return cudaGetLastError()==cudaSuccess;
}
