#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace ncx {

struct PinnedPrefix {
    std::size_t count = 0;
    uint64_t bytes = 0;
};

// ends contains the cumulative size of each expert in priority order.
// A refused allocation halves the requested bytes, keeping whole experts.
template <class Allocate>
PinnedPrefix try_pinned_expert_prefix(const std::vector<uint64_t>& ends, Allocate&& allocate) {
    auto end = ends.end();
    for (int attempt = 0; attempt < 4 && end != ends.begin(); ++attempt) {
        const uint64_t bytes = *(end - 1);
        if (bytes == 0) break;
        if (allocate(bytes)) return {static_cast<std::size_t>(end - ends.begin()), bytes};
        end = std::upper_bound(ends.begin(), end, bytes / 2);
    }
    return {};
}

}  // namespace ncx
