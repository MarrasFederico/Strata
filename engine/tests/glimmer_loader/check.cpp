// Exercise the real GGUF loader. Record packing decisions without invoking any GPU kernels.
#include "glimmer_model.hpp"
#include "glimmer_runtime_flags.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>
#include <tuple>

namespace {
using Calls = std::multiset<std::tuple<int, int, bool>>;
Calls q4k_calls, tile_calls;

Calls expected(bool enabled, bool sliced, bool split, bool large) {
    Calls calls = {{256, 16, enabled}};  // output
    if (!large) {
        for (int i = 0; i < 3; ++i) calls.emplace(256, 256, enabled);  // query, gate, output
        if (split) {
            calls.emplace(256, 128, enabled);
            calls.emplace(256, 128, enabled);
        }
    }
    if (!sliced) {
        calls.emplace(256, 512, enabled);
        calls.emplace(256, 512, enabled);
        calls.emplace(512, 256, enabled);
    }
    return calls;
}
}  // namespace

namespace strata::glimmer::v70 {
bool pack_supported(int, int, int in, int out, bool enabled) {
    q4k_calls.emplace(in, out, enabled);
    return false;  // Always allow the loader to check the second predicate too.
}
bool pack_q4k(const uint8_t*, uint8_t*, int, int) { std::abort(); }
}  // namespace strata::glimmer::v70

namespace strata::glimmer::tiles70 {
Kind kind_of(int, int, int in, int out, bool enabled) {
    tile_calls.emplace(in, out, enabled);
    return kNone;
}
size_t packed_bytes(Kind, int, int) { std::abort(); }
bool pack(Kind, int, const uint8_t*, uint8_t*, int, int) { std::abort(); }
}  // namespace strata::glimmer::tiles70

int main() {
    using namespace strata::glimmer;
    int failed = 0, cases = 0;
    for (const std::string layout : {"split", "stacked", "large"}) {
        for (bool sliced : {false, true}) {
            for (int mask = 0; mask < 4; ++mask) {
                const bool q4k = mask & 1, tiles = mask & 2;
                const auto flags = GlimmerRuntimeFlags::from_env([&](const char* name) -> const char* {
                    if (!std::strcmp(name, "GLIMMER_PACK_Q4K")) return q4k ? "1" : "0";
                    if (!std::strcmp(name, "GLIMMER_TILES70")) return tiles ? "1" : "0";
                    return nullptr;
                });
                GlimmerLoadOptions opts;
                opts.pack_q4k_sm70 = flags.pack_q4k;
                opts.tiles70_sm70 = flags.tiles70;
                opts.cpu_ffn_groups[0] = sliced ? 1 : 0;
                q4k_calls.clear();
                tile_calls.clear();
                GlimmerModelData model;
                model.load(layout + ".gguf", "", 1, 0, opts);
                ++cases;
                const auto& layer = model.layers.at(0);
                const bool stacked = layer.wkv.d_ptr != nullptr;
                const bool q_ok = q4k_calls == expected(q4k, sliced, layout == "split", layout == "large");
                const bool t_ok = tile_calls == expected(tiles, sliced, layout == "split", layout == "large");
                if (!q_ok || !t_ok || stacked != (layout == "stacked") || layer.host_ffn.active() != sliced) {
                    std::fprintf(stderr, "%s sliced=%d q4k=%d tiles=%d: stacked=%d q4k_ok=%d tiles_ok=%d\n",
                                 layout.c_str(), sliced, q4k, tiles, stacked, q_ok, t_ok);
                    ++failed;
                }
            }
        }
    }
    std::printf("Glimmer loader: %d failures in %d cases\n", failed, cases);
    return failed ? 1 : 0;
}
