// SPDX-License-Identifier: MIT
// Linux amdgpu counter fixtures for Inkling. No GPU or HIP runtime needed.
#include "ink_hip_vram.hpp"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>

#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr, "line %d: %s\n", __LINE__, #expr); return 1; } } while (0)

int main() {
    namespace fs = std::filesystem;
    constexpr size_t MiB = 1u << 20;
    char root[] = "ink-hip-vram-XXXXXX";
    CHECK(::mkdtemp(root));
    struct Cleanup {
        fs::path dir;
        ~Cleanup() { std::error_code ec; fs::remove_all(dir, ec); }
    } cleanup{root};
    const auto card = fs::path(root) / "0001:ab:00.1";
    fs::create_directory(card);
    const auto total = card / "mem_info_vram_total";
    const auto used = card / "mem_info_vram_used";

    ink_hip::AmdgpuVram vram;
    const auto driver = 3586 * MiB;
    vram.bind("0001:AB:00.1", root);
    CHECK(vram.limit(driver) == driver);
    std::ofstream(total) << 16304 * MiB << '\n';
    vram.bind("0001:AB:00.1", root);
    CHECK(vram.available() && vram.limit(driver) == driver);

    // #12156: HIP alone permits growth above the 2000 MiB floor while the card is already below it.
    std::ofstream(used) << 14658 * MiB << '\n';
    CHECK(vram.limit(driver) == 1646 * MiB);
    CHECK(vram.limit(1024 * MiB) == 1024 * MiB);
    std::ofstream(used) << 15000 * MiB;
    CHECK(vram.limit(driver) == 1304 * MiB);
    std::ofstream(used) << 16305 * MiB;
    CHECK(vram.limit(driver) == 0);

    for (const char* bad : {"", "-1", "123oops", "18446744073709551616"}) {
        std::ofstream(used) << bad << '\n';
        CHECK(vram.limit(driver) == driver);
    }
    std::ofstream(used) << 14658 * MiB;
    vram.bind("0000:ab:00.1", root);
    CHECK(!vram.available() && vram.limit(driver) == driver);
    vram.bind("0001:ab:00.0", root);
    CHECK(!vram.available());
    std::ofstream(total) << 0;
    vram.bind("0001:ab:00.1", root);
    CHECK(!vram.available());
    return 0;
}
