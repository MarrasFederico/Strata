#include "ncx_ram_pin.hpp"

#include <cstdio>
#include <cstdlib>

int main() {
    const std::vector<uint64_t> experts{3, 7, 11, 20, 32};
    const auto full = ncx::try_pinned_expert_prefix(experts, [](uint64_t) { return true; });
    if (full.count != 5 || full.bytes != 32) return 1;

    std::vector<uint64_t> tried;
    const auto retry = ncx::try_pinned_expert_prefix(experts, [&](uint64_t bytes) {
        tried.push_back(bytes);
        return bytes <= 3;
    });
    if (retry.count != 1 || retry.bytes != 3 || tried != std::vector<uint64_t>{32, 11, 3}) return 2;

    tried.clear();
    const auto none = ncx::try_pinned_expert_prefix({1, 2, 4, 8, 16, 32, 64}, [&](uint64_t bytes) {
        tried.push_back(bytes);
        return false;
    });
    if (none.count != 0 || none.bytes != 0 || tried != std::vector<uint64_t>{64, 32, 16, 8}) return 3;

    const auto empty = ncx::try_pinned_expert_prefix({}, [](uint64_t) {
        std::fputs("an empty cache must not allocate\n", stderr);
        std::exit(4);
        return false;
    });
    return empty.count == 0 && empty.bytes == 0 ? 0 : 5;
}
