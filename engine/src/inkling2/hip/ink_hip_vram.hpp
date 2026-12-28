// Device-wide VRAM from Linux amdgpu. No HIP dependency so the counters can be tested on a CPU.
#pragma once

#include <algorithm>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace ink_hip {

class AmdgpuVram {
    char used_path_[256]{};
    uint64_t total_ = 0;

    static bool counter(const char* path, uint64_t& value) {
        std::FILE* file = std::fopen(path, "r");
        if (!file) return false;
        char buf[32];
        size_t n = std::fread(buf, 1, sizeof(buf), file);
        const bool ok = !std::ferror(file);
        std::fclose(file);
        if (!ok || n == sizeof(buf)) return false;
        if (n && buf[n - 1] == '\n') --n;
        auto r = std::from_chars(buf, buf + n, value);
        return r.ec == std::errc{} && r.ptr == buf + n;
    }

public:
    // Cache the capacity and the file name, never the headroom. HIP can report the PCI address in upper case.
    void bind(const char* pci, const char* root = "/sys/bus/pci/devices") {
        total_ = 0;
        if (std::strlen(pci) != 12 || pci[4] != ':' || pci[7] != ':' || pci[10] != '.') return;
        char bdf[13]{};
        for (int i = 0; i < 12; ++i) {
            char c = pci[i];
            if (c >= 'A' && c <= 'F') c += 'a' - 'A';
            if (i != 4 && i != 7 && i != 10 && !std::strchr("0123456789abcdef", c)) return;
            bdf[i] = c;
        }
        char path[sizeof(used_path_)];
        int n = std::snprintf(path, sizeof(path), "%s/%s/mem_info_vram_total", root, bdf);
        uint64_t total = 0;
        if (n < 0 || size_t(n) >= sizeof(path) || !counter(path, total)) return;
        std::snprintf(used_path_, sizeof(used_path_), "%s/%s/mem_info_vram_used", root, bdf);
        total_ = total;
    }

    bool available() const { return total_ != 0; }

    size_t limit(size_t driver_free) const {
        uint64_t used = 0;
        if (!available() || !counter(used_path_, used)) return driver_free;
        return used >= total_ ? 0 : std::min<uint64_t>(driver_free, total_ - used);
    }
};

}  // namespace ink_hip
