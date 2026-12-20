#pragma once
// Included only by STRATA_ENABLE_HIP builds. CUDA builds use NVIDIA headers.
#if defined(_WIN32)
// hip_runtime.h pulls in <windows.h> on Windows: keep its min/max macros and the rarely used APIs out of the engine.
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#endif
#include <cstdlib>
#if defined(_WIN32)
#include <atomic>
#include <cstdio>
#include <limits>
#include <malloc.h>
#include <new>
#include <mutex>
#include <unordered_set>
#endif
#include <hip/hip_runtime.h>
#include <hip/hip_version.h>
// Do not let HIP's legacy macro corrupt libstdc++ attribute names.
#ifdef __noinline__
#undef __noinline__
#endif
#define cudaDevAttrMaxSharedMemoryPerBlockOptin hipDeviceAttributeMaxSharedMemoryPerBlock
#define cudaDevAttrMultiProcessorCount hipDeviceAttributeMultiprocessorCount
#define cudaDevAttrClockRate hipDeviceAttributeClockRate
#define cudaDevAttrMemoryClockRate hipDeviceAttributeMemoryClockRate
#define cudaDevAttrGlobalMemoryBusWidth hipDeviceAttributeMemoryBusWidth
#define cudaDevAttrComputeCapabilityMajor hipDeviceAttributeComputeCapabilityMajor
#define cudaDevAttrComputeCapabilityMinor hipDeviceAttributeComputeCapabilityMinor
#define cudaDevAttrIntegrated hipDeviceAttributeIntegrated
#define cudaDeviceGetAttribute hipDeviceGetAttribute
#define cudaDeviceGetPCIBusId hipDeviceGetPCIBusId
#define cudaDeviceCanAccessPeer hipDeviceCanAccessPeer
#define cudaDeviceEnablePeerAccess hipDeviceEnablePeerAccess
#define cudaDeviceDisablePeerAccess hipDeviceDisablePeerAccess
#define cudaDeviceProp hipDeviceProp_t
#define cudaDeviceSynchronize hipDeviceSynchronize
#define cudaDriverGetVersion hipDriverGetVersion
#define cudaErrorNotReady hipErrorNotReady
#define cudaErrorMemoryAllocation hipErrorOutOfMemory
#define cudaErrorPeerAccessAlreadyEnabled hipErrorPeerAccessAlreadyEnabled
#define cudaErrorStreamCaptureUnsupported hipErrorStreamCaptureUnsupported
#define cudaError_t hipError_t
#define cudaEventCreate hipEventCreate
#define cudaEventCreateWithFlags hipEventCreateWithFlags
#define cudaEventDestroy hipEventDestroy
#define cudaEventDisableTiming hipEventDisableTiming
#define cudaEventBlockingSync hipEventBlockingSync
#define cudaEventElapsedTime hipEventElapsedTime
#define cudaEventQuery hipEventQuery
#define cudaEventRecord hipEventRecord
#define cudaEventSynchronize hipEventSynchronize
#define cudaEvent_t hipEvent_t
#define cudaFree hipFree
#if defined(_WIN32)
#define cudaFreeHost ::strata::hip_compat::host_free   // also frees the registered pages of host_alloc_registered
#elif HIP_VERSION_MAJOR < 7
#define cudaFreeHost hipHostFree
#else
#define cudaFreeHost hipFreeHost
#endif
#define cudaFuncAttributeMaxDynamicSharedMemorySize hipFuncAttributeMaxDynamicSharedMemorySize
#define cudaFuncAttributePreferredSharedMemoryCarveout hipFuncAttributePreferredSharedMemoryCarveout
#define cudaGetDevice hipGetDevice
#define cudaGetDeviceCount hipGetDeviceCount
#define cudaGetDeviceProperties hipGetDeviceProperties
#define cudaGetErrorString hipGetErrorString
#define cudaGetLastError hipGetLastError
#define cudaGraphDestroy hipGraphDestroy
#define cudaGraphExecDestroy hipGraphExecDestroy
#define cudaGraphExec_t hipGraphExec_t
#define cudaGraphGetNodes hipGraphGetNodes
#define cudaGraphLaunch hipGraphLaunch
#define cudaGraphUpload hipGraphUpload
#define cudaGraph_t hipGraph_t
#define cudaHostAlloc(...) (::strata::hip_compat::host_alloc(__VA_ARGS__))
#if HIP_VERSION_MAJOR < 7
#define cudaHostAllocDefault hipHostMallocDefault
#define cudaHostAllocMapped hipHostMallocMapped
#define cudaHostAllocPortable hipHostMallocPortable
#else
#define cudaHostAllocDefault hipHostAllocDefault
#define cudaHostAllocMapped hipHostAllocMapped
#define cudaHostAllocPortable hipHostAllocPortable
#endif
#define cudaHostGetDevicePointer hipHostGetDevicePointer
#define cudaHostRegister hipHostRegister
#define cudaHostRegisterMapped hipHostRegisterMapped
#define cudaHostRegisterPortable hipHostRegisterPortable
#define cudaHostRegisterReadOnly hipHostRegisterReadOnly
#define cudaHostUnregister hipHostUnregister
#define cudaLaunchHostFunc hipLaunchHostFunc
#define cudaMalloc hipMalloc
#define cudaOccupancyMaxActiveBlocksPerMultiprocessor hipOccupancyMaxActiveBlocksPerMultiprocessor
#define cudaMallocHost(...) (::strata::hip_compat::malloc_host(__VA_ARGS__))
#if defined(_WIN32)
// Windows: hipMemGetInfo counts this process's own allocations only, so the desktop's and other programs' share of
// the card is invisible to it, and VRAM sized by it overfills the card (WDDM then moves memory out to system RAM and
// the GPU slows down).  Its free figure is lowered by what Windows' video memory budget for this process withholds
// (src/core/device.cu; STRATA_WDDM_BUDGET=0: hipMemGetInfo as it is).
namespace strata::hip_compat {
hipError_t mem_get_info(size_t* free_bytes, size_t* total_bytes);
}
#define cudaMemGetInfo ::strata::hip_compat::mem_get_info
#else
#define cudaMemGetInfo hipMemGetInfo
#endif
#define cudaMemcpy hipMemcpy
#define cudaMemcpy2DAsync hipMemcpy2DAsync
#define cudaMemcpyAsync hipMemcpyAsync
#define cudaMemcpyPeerAsync hipMemcpyPeerAsync
#define cudaMemcpyPeer hipMemcpyPeer
#define cudaMemcpyDefault hipMemcpyDefault
#define cudaMemcpyDeviceToDevice hipMemcpyDeviceToDevice
#define cudaMemcpyDeviceToHost hipMemcpyDeviceToHost
#define cudaMemcpyHostToDevice hipMemcpyHostToDevice
#define cudaMemset hipMemset
#define cudaMemsetAsync hipMemsetAsync
#define cudaPeekAtLastError hipPeekAtLastError
#define cudaRuntimeGetVersion hipRuntimeGetVersion
#define cudaSetDevice hipSetDevice
#define cudaStreamBeginCapture hipStreamBeginCapture
#define cudaStreamCaptureModeThreadLocal hipStreamCaptureModeThreadLocal
#define cudaStreamCaptureModeGlobal hipStreamCaptureModeGlobal
#define cudaErrorInvalidValue hipErrorInvalidValue
#ifndef CUDART_CB
#define CUDART_CB
#endif
#define cudaStreamCaptureStatus hipStreamCaptureStatus
#define cudaStreamCaptureStatusNone hipStreamCaptureStatusNone
#define cudaStreamCreate hipStreamCreate
#define cudaStreamCreateWithFlags hipStreamCreateWithFlags
#define cudaStreamDestroy hipStreamDestroy
#define cudaStreamEndCapture hipStreamEndCapture
#define cudaStreamIsCapturing hipStreamIsCapturing
#define cudaStreamNonBlocking hipStreamNonBlocking
#define cudaStreamQuery hipStreamQuery
#define cudaStreamSynchronize hipStreamSynchronize
#define cudaStreamWaitEvent hipStreamWaitEvent
#define cudaStream_t hipStream_t
#define cudaSuccess hipSuccess

namespace strata::hip_compat {
inline bool mapped_coherent_enabled() noexcept {
    static const bool on = [] {
        const char* v = std::getenv("STRATA_HIP_MAPPED_COHERENT");
        return !(v != nullptr && v[0] == '0');
    }();
    return on;
}
template <typename T>
inline hipError_t host_alloc(T** pointer, size_t bytes, unsigned int flags = cudaHostAllocDefault) {
#if defined(_WIN32)
    // Windows WDDM: hipHostMallocMapped without hipHostMallocCoherent allocates cached host pages
    // whose CPU writes and GPU PCIe reads/atomics do not snoop each other, causing doorbell hangs
    // and stale y_miss reads.  STRATA_HIP_MAPPED_COHERENT=0 restores plain flags for diagnostics.
    if ((flags & cudaHostAllocMapped) != 0u && mapped_coherent_enabled()) {
        flags |= hipHostMallocCoherent;
    }
#endif
    return hipHostMalloc(reinterpret_cast<void**>(pointer), bytes, flags);
}
#if defined(_WIN32)
// Windows guests whose driver refuses EVERY hipHostMalloc (Hyper-V GPU-P, #10086) can still register ordinary pages.
// host_alloc is unchanged: only the allocators for buffers the engine cannot run without call host_alloc_registered
// (pin_budget.hpp), so optional buffers keep degrading to pageable memory instead of spending pinned budget.
// STRATA_HIP_STAGING_HOST_REGISTER: unset = only when even a 4 KiB pinned allocation is refused (a real shortage keeps
// failing as before); "0" = never; "1" = always (to exercise the path on a machine whose driver allocation works).
struct RegisteredHost {
    std::mutex mu;
    std::unordered_set<void*> pages;
    std::atomic<bool> any{false};   // set at the first registration, never cleared: until then host_free skips the lookup
};
inline RegisteredHost& registered_host() { static RegisteredHost r; return r; }
inline int host_register_setting() noexcept {
    static const int s = [] {
        const char* v = std::getenv("STRATA_HIP_STAGING_HOST_REGISTER");
        if (v && v[0] == '0' && v[1] == '\0') return 0;
        if (v && v[0] == '1' && v[1] == '\0') return 1;
        return -1;
    }();
    return s;
}
// Decided once, BEFORE the expert arena pins anything (pin_reserve_take primes it): a refusal later could just be the
// WDDM ceiling, and must not be mistaken for a driver that cannot pin at all.
inline bool host_pinning_unavailable() {
    static const bool absent = [] {
        if (host_register_setting() >= 0) return host_register_setting() == 1;
        void* p = nullptr;
        const hipError_t e = hipHostMalloc(&p, 4096, hipHostMallocMapped | hipHostMallocCoherent);
        if (e == hipSuccess) {
#if HIP_VERSION_MAJOR < 7
            (void) hipHostFree(p);
#else
            (void) hipFreeHost(p);
#endif
            return false;
        }
        (void) hipGetLastError();
        return e == hipErrorOutOfMemory;
    }();
    return absent;
}
inline hipError_t host_alloc_registered(void** out, size_t bytes, unsigned int flags) {
    constexpr size_t page = 4096;
    if (!out || bytes == 0 || bytes > (std::numeric_limits<size_t>::max)() - (page - 1))
        return hipErrorInvalidValue;
    const size_t n = (bytes + page - 1) & ~(page - 1);
    void* p = _aligned_malloc(n, page);
    if (!p) return hipErrorOutOfMemory;
    const bool mapped = (flags & cudaHostAllocMapped) != 0u;
    unsigned int reg = mapped ? hipHostRegisterMapped : 0u;
    if ((flags & cudaHostAllocPortable) != 0u) reg |= hipHostRegisterPortable;
    const hipError_t e = hipHostRegister(p, n, reg);
    if (e != hipSuccess) {
        _aligned_free(p);
        (void) hipGetLastError();
        return e;
    }
    const auto release = [p] {
        if (hipHostUnregister(p) == hipSuccess) _aligned_free(p);
        (void) hipGetLastError();
    };
    if (mapped) {
        void* device = nullptr;
        const hipError_t status = hipHostGetDevicePointer(&device, p, 0);
        if (status != hipSuccess || !device) {
            release();
            return status != hipSuccess ? status : hipErrorInvalidValue;
        }
    }
    auto& registered = registered_host();
    try {
        std::lock_guard<std::mutex> g(registered.mu);
        registered.pages.insert(p);
        registered.any.store(true, std::memory_order_release);
    } catch (const std::bad_alloc&) {
        release();
        return hipErrorOutOfMemory;
    }
    static const bool told = [] {
        std::fprintf(stderr, "strata: hipHostMalloc is unavailable on this system: required host buffers use registered pages\n");
        return true;
    }();
    (void) told;
    *out = p;
    return hipSuccess;
}
// Pages from host_alloc_registered are unregistered and released here; everything else goes to the HIP free.
inline hipError_t host_free(void* p) {
    bool mine = false;
    if (registered_host().any.load(std::memory_order_acquire)) {
        std::lock_guard<std::mutex> g(registered_host().mu);
        mine = registered_host().pages.count(p) != 0;
    }
    if (!mine) {
#if HIP_VERSION_MAJOR < 7
        return hipHostFree(p);
#else
        return hipFreeHost(p);
#endif
    }
    const hipError_t e = hipHostUnregister(p);
    if (e != hipSuccess) return e;   // still pinned: leaking is safer than releasing
    {
        std::lock_guard<std::mutex> g(registered_host().mu);
        registered_host().pages.erase(p);
    }
    _aligned_free(p);
    return hipSuccess;
}
#endif
template <typename T>
inline hipError_t malloc_host(T** pointer, size_t bytes) {
    return hipHostMalloc(reinterpret_cast<void**>(pointer), bytes, hipHostMallocDefault);
}
}  // namespace strata::hip_compat

template <typename Kernel>
inline hipError_t cudaFuncSetAttribute(Kernel kernel, hipFuncAttribute attribute, int value) {
    return hipFuncSetAttribute(reinterpret_cast<const void*>(kernel), attribute, value);
}
inline hipError_t cudaGraphInstantiate(hipGraphExec_t* exec, hipGraph_t graph, unsigned long long flags) {
    return hipGraphInstantiateWithFlags(exec, graph, flags);
}
inline hipError_t cudaGraphInstantiate(hipGraphExec_t* exec, hipGraph_t graph,
                                     hipGraphNode_t* error, char* log, size_t size) {
    return hipGraphInstantiate(exec, graph, error, log, size);
}
#define __trap() __builtin_trap()   // the compiled-out sm_80 paths (never selected on AMD)
#define cudaMemcpyToSymbol(symbol, ...) hipMemcpyToSymbol(HIP_SYMBOL(symbol), __VA_ARGS__)
#define cudaMemcpyFromSymbol(dst, symbol, ...) hipMemcpyFromSymbol(dst, HIP_SYMBOL(symbol), __VA_ARGS__)

#include "intrinsics.hpp"
