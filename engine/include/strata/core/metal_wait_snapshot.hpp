#pragma once

#include <cstdint>

namespace strata::metal_engine {

// ExpertStream totals exclude prompt reads. Its windows need not match the serve loop's decode windows.
struct MetalWaitSnapshot {
    const void* stream = nullptr;
    uint64_t windows = 0;
    double wait_ms = 0, miss_wait_ms = 0, late_wait_ms = 0;
    uint64_t miss_wait_cuts = 0, late_wait_cuts = 0;

    MetalWaitSnapshot delta_to(const MetalWaitSnapshot& end) const {
        // Skip a missing, replaced or reset stream rather than subtract unrelated counters.
        if (!stream || stream != end.stream || end.windows <= windows ||
            end.wait_ms < wait_ms || end.miss_wait_ms < miss_wait_ms || end.late_wait_ms < late_wait_ms ||
            end.miss_wait_cuts < miss_wait_cuts || end.late_wait_cuts < late_wait_cuts) return {};
        return {stream, end.windows - windows, end.wait_ms - wait_ms,
                end.miss_wait_ms - miss_wait_ms, end.late_wait_ms - late_wait_ms,
                end.miss_wait_cuts - miss_wait_cuts, end.late_wait_cuts - late_wait_cuts};
    }
};

MetalWaitSnapshot stream_wait_snapshot();

}  // namespace strata::metal_engine
