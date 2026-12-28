#ifndef OPENMX_LNO_CUDA_H
#define OPENMX_LNO_CUDA_H

#include <cuda_runtime_api.h>
#include <cusolverDn.h>

/* One workspace per local solver. Only allocations survive a change of
   projected basis. The caller selects a single visible device per rank. */
typedef struct {
  cusolverDnHandle_t handle;
  int *info;
  double *problem, *work;
  size_t capacity;
  int lwork;
} LnoCuda;

static void lno_cuda_release(LnoCuda *gpu)
{
  if (gpu->work) cudaFree(gpu->work);
  if (gpu->problem) cudaFree(gpu->problem);
  if (gpu->info) cudaFree(gpu->info);
  if (gpu->handle) cusolverDnDestroy(gpu->handle);
  *gpu = (LnoCuda){0};
}

static int lno_cuda_reserve(double **ptr, size_t count)
{
  if (count > SIZE_MAX/sizeof(double)) return 0;
  double *old = *ptr;
  *ptr = NULL;
  if (old && cudaFree(old) != cudaSuccess) return 0;
  return cudaMalloc((void **)ptr,count*sizeof(double)) == cudaSuccess;
}

/* Return zero for a runtime failure. A completed solve reports its
   numerical status separately, as in LAPACK. */
static int lno_cuda_solve(LnoCuda *gpu, int n, const double *h, const double *s,
                          double *values, double *vectors, double *factor, int *info)
{
  size_t elements = (size_t)n*n, bytes = elements*sizeof(double);
  size_t count = 2*elements+n;
  if (!gpu->handle) {
    int devices;
    if (cudaGetDeviceCount(&devices) != cudaSuccess || devices != 1 ||
        cusolverDnCreate(&gpu->handle) != CUSOLVER_STATUS_SUCCESS ||
        cudaMalloc((void **)&gpu->info,sizeof(int)) != cudaSuccess) return 0;
  }
  if (count > gpu->capacity) {
    if (!lno_cuda_reserve(&gpu->problem,count)) return 0;
    gpu->capacity = count;
  }
  double *a = gpu->problem, *b = a+elements, *w = b+elements;
  int length;
  const cusolverEigType_t type = CUSOLVER_EIG_TYPE_1;
  const cusolverEigMode_t mode = CUSOLVER_EIG_MODE_VECTOR;
  const cublasFillMode_t uplo = CUBLAS_FILL_MODE_LOWER;
  if (cusolverDnDsygvd_bufferSize(gpu->handle,type,mode,uplo,n,a,n,b,n,w,&length)
      != CUSOLVER_STATUS_SUCCESS || length <= 0) return 0;
  if (length > gpu->lwork) {
    if (!lno_cuda_reserve(&gpu->work,length)) return 0;
    gpu->lwork = length;
  }
  if (cudaMemcpy(a,h,bytes,cudaMemcpyHostToDevice) != cudaSuccess ||
      cudaMemcpy(b,s,bytes,cudaMemcpyHostToDevice) != cudaSuccess ||
      cusolverDnDsygvd(gpu->handle,type,mode,uplo,n,a,n,b,n,w,gpu->work,
                       gpu->lwork,gpu->info) != CUSOLVER_STATUS_SUCCESS ||
      cudaMemcpy(info,gpu->info,sizeof(int),cudaMemcpyDeviceToHost) != cudaSuccess)
    return 0;
  if (*info) return *info > 0;

  /* Synchronous copies on the handle's default stream also retrieve the
     lower Cholesky factor needed for the common condition estimate. */
  return cudaMemcpy(vectors,a,bytes,cudaMemcpyDeviceToHost) == cudaSuccess &&
         cudaMemcpy(factor,b,bytes,cudaMemcpyDeviceToHost) == cudaSuccess &&
         cudaMemcpy(values,w,n*sizeof(double),cudaMemcpyDeviceToHost) == cudaSuccess;
}

#endif
