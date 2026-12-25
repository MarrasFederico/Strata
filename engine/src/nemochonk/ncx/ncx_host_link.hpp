// Optional Linux context for the measured pinned copy rate. Never used for placement.
#pragma once
#include <cctype>
#include <fstream>
#include <string>

namespace ncx {

inline std::string format_host_link_detail(const std::string& speed, const std::string& width,
                                           const std::string& iommu) {
    std::string out;
    // sysfs reports "Unknown" and width 0 on devices without a negotiated link.
    if (!speed.empty() && speed.front() >= '1' && speed.front() <= '9' && speed.find(" GT/s") != std::string::npos)
        out = speed;
    if (!width.empty() && width.front() != '0' && width.find_first_not_of("0123456789") == std::string::npos)
        out += (out.empty() ? "x" : ", x") + width;
    if (!iommu.empty() && iommu != "unknown" && iommu != "Unknown")
        out += (out.empty() ? "iommu=" : ", iommu=") + iommu;
    return out;
}

inline std::string host_link_detail(std::string bdf, const std::string& root = "/sys/bus/pci/devices") {
    if (bdf.empty() || bdf.find_first_not_of("0123456789abcdefABCDEF:.") != std::string::npos ||
        bdf.find("..") != std::string::npos) return {};
    for (char& c : bdf) c = (char)std::tolower((unsigned char)c);
    const auto read = [&](const char* name) {
        std::ifstream file(root + "/" + bdf + "/" + name);
        std::string value;
        std::getline(file, value);
        return value;
    };
    return format_host_link_detail(read("current_link_speed"), read("current_link_width"), read("iommu_group/type"));
}

}  // namespace ncx
