#pragma once

// A snapshot for the Linux HIP watchdog. A slow link can also be idle, so report the
// negotiated speed and width without inferring why the card stopped making progress.
#include <fstream>
#include <string>
#include <string_view>

namespace strata::core {

inline std::string normalize_pcie_bdf(std::string_view bdf) {
    if (bdf.size() != 12 && bdf.size() != 13) return {};
    const size_t domain = bdf.size() - 8;
    if (bdf[domain] != ':' || bdf[domain + 3] != ':' || bdf[domain + 6] != '.') return {};
    if (bdf.back() < '0' || bdf.back() > '7' || bdf[domain + 4] > '1') return {};
    std::string out(bdf);
    for (size_t i = 0; i < out.size(); ++i) {
        if (i == domain || i == domain + 3 || i == domain + 6) continue;
        char c = out[i];
        if (c >= 'A' && c <= 'F') {
            out[i] = static_cast<char>(c - 'A' + 'a');
        } else if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) {
            return {};
        }
    }
    return out;
}

inline std::string pcie_link_line(std::string_view address, const std::string& root = "/sys/bus/pci/devices") {
    const std::string bdf = normalize_pcie_bdf(address);
    if (bdf.empty()) return {};
    auto link = [&](const char* which) -> std::string {
        const std::string prefix = root + "/" + bdf + "/" + which + "_link_";
        std::ifstream speed(prefix + "speed"), lanes(prefix + "width");
        std::string value, unit, suffix, extra;
        int width = 0;
        if (!(speed >> value >> unit) || unit != "GT/s" || (speed >> suffix && (suffix != "PCIe" || speed >> extra)))
            return {};
        if (value.find_first_not_of("0123456789.") != std::string::npos ||
            value.find_first_of("123456789") == std::string::npos || value.front() == '.' || value.back() == '.' ||
            value.find('.') != value.rfind('.')) return {};
        if (!(lanes >> width) || lanes >> extra || width < 1 || width > 32) return {};
        return value + " GT/s x" + std::to_string(width);
    };
    const std::string current = link("current");
    if (current.empty()) return {};
    const std::string maximum = link("max");
    return "PCIe " + bdf + " current " + current + (maximum.empty() ? "" : ", max " + maximum);
}

}  // namespace strata::core
