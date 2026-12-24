#pragma once

// Private to the CPU loader test. Only emulate allocation and upload on one device.
#include <cstddef>
#include <cstdlib>
#include <cstring>

using cudaError_t = int;
using cudaStream_t = void*;
struct cudaDeviceProp { int multiProcessorCount, memoryBusWidth; };
enum { cudaSuccess, cudaHostAllocDefault, cudaMemcpyHostToDevice, cudaDevAttrMultiProcessorCount, cudaDevAttrClockRate };

inline const char* cudaGetErrorString(int) { return "unexpected loader operation"; }
inline int cudaSetDevice(int device) { return device == 0 ? cudaSuccess : 1; }
inline int cudaMalloc(void** ptr, std::size_t bytes) {
    *ptr = std::malloc(bytes);
    return *ptr ? cudaSuccess : 1;
}
inline int cudaFree(void* ptr) {
    std::free(ptr);
    return cudaSuccess;
}
inline int cudaMemcpy(void* dst, const void* src, std::size_t bytes, int kind) {
    if (kind != cudaMemcpyHostToDevice) std::abort();
    std::memcpy(dst, src, bytes);
    return cudaSuccess;
}

inline int cudaGetDeviceProperties(cudaDeviceProp*, int) { std::abort(); }
inline int cudaDeviceGetAttribute(int*, int, int) { std::abort(); }
inline int cudaMemGetInfo(std::size_t*, std::size_t*) { std::abort(); }
inline int cudaFreeHost(void*) { std::abort(); }
inline int cudaHostAlloc(void**, std::size_t, int) { std::abort(); }
