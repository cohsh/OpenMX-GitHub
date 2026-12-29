#ifndef OPENMX_CUDA_DEVICE_H
#define OPENMX_CUDA_DEVICE_H

#include <cuda_runtime_api.h>

static inline int single_cuda_device(void)
{
  int count;
  return cudaGetDeviceCount(&count)==cudaSuccess && count==1;
}

#endif
