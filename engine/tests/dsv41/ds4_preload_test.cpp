// Preload reports the layer-specific blob sizes, including layout gaps but excluding slot padding.
#include "ds4_store.hpp"

#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace {
using namespace strata::ds4;

bool check(os::fd_t fd, const std::vector<ExpertStore::LayerGeo>& layers) {
    ExpertStore::Cfg cfg;
    cfg.threads = 2;
    cfg.budget_bytes = 1 << 20;
    ExpertStore store;
    if (!store.init(cfg, layers, {os::kBadFd}, {fd}) || store.slots_max() < 4) return false;

    uint64_t bytes = 0;
    if (store.preload({{0, 0}}, store.slots_max(), &bytes) != 0 || bytes != 0) return false;
    // Only the first four entries fit the limit. One is invalid and one is a duplicate.
    const size_t leave = store.slots_max() - 4;
    if (store.preload({{0, 0}, {-1, 0}, {0, 0}, {1, 0}, {1, 1}}, leave, &bytes) != 2) return false;
    if (bytes != layers[0].blob + layers[1].blob || store.find(1, 1) >= 0) return false;
    // A background preload accumulates across batches, skipping an already warm expert.
    if (store.preload({{0, 0}, {1, 1}}, 0, &bytes) != 1 || bytes != layers[0].blob + 2 * layers[1].blob)
        return false;
    if (store.preload({{0, 1}}, 0) != 1 || store.stats().fails != 0) return false;
    for (int l = 0; l < 2; ++l) {
        for (int e = 0; e < 2; ++e) {
            const int slot = store.find(l, e);
            if (slot < 0) return false;
            for (int r = 0; r < 3; ++r) {
                const auto* p = store.mat(slot, r);
                if (p[0] != 1 + 40 * l + 10 * r + e || p[layers[l].bytes[r] - 1] != p[0]) return false;
            }
        }
    }
    return true;
}
}  // namespace

int main() {
    using namespace strata::ds4;
    namespace fs = std::filesystem;
    const auto id = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto dir = fs::temp_directory_path() / ("ds4-preload-" + std::to_string(id));
    if (!fs::create_directory(dir)) return 1;
    const auto path = dir / "experts.bin";
    std::vector<ExpertStore::LayerGeo> layers(2);
    std::ofstream out(path, std::ios::binary);
    for (int l = 0; l < 2; ++l) {
        auto& g = layers[l];
        g.n_exp = 2;
        for (int r = 0; r < 3; ++r) {
            g.file[r] = 0;
            g.off[r] = (uint64_t) out.tellp();
            g.stride[r] = g.bytes[r] = 256 * (l + 1);
            g.tr[r] = g.blob;
            g.blob += g.bytes[r] + ExpertStore::kSlack;
            for (int e = 0; e < g.n_exp; ++e) out << std::string(g.bytes[r], (char) (1 + 40 * l + 10 * r + e));
        }
    }
    out.close();
    const auto name = path.u8string();
    const auto fd = os::open_overlapped_random(std::string(name.begin(), name.end()));
    const bool ok = out && fd != os::kBadFd && check(fd, layers);
    if (fd != os::kBadFd) os::close_fd(fd);
    fs::remove(path);
    fs::remove(dir);
    if (!ok) std::fprintf(stderr, "ExpertStore preload count, blob bytes or matrix data mismatch\n");
    return ok ? 0 : 1;
}
