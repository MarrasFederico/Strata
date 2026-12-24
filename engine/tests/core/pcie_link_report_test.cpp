// Linux HIP stall diagnostics without a GPU or a real stall.
#include "strata/core/pcie_link_report.hpp"

#include <cstdio>
#include <cstdlib>
#include <sys/stat.h>
#include <unistd.h>

using namespace strata::core;

namespace {
int failed = 0;
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #x); ++failed; } } while (0)

void put(const std::string& path, const char* text) {
    std::FILE* f = std::fopen(path.c_str(), "w");
    if (f == nullptr) { std::fprintf(stderr, "cannot write %s\n", path.c_str()); ++failed; return; }
    std::fputs(text, f);
    std::fclose(f);
}

void write_link(const std::string& dir, const char* cur_spd, const char* cur_w,
                const char* max_spd, const char* max_w) {
    mkdir(dir.c_str(), 0755);
    if (cur_spd != nullptr) put(dir + "/current_link_speed", cur_spd);
    if (cur_w != nullptr) put(dir + "/current_link_width", cur_w);
    if (max_spd != nullptr) put(dir + "/max_link_speed", max_spd);
    if (max_w != nullptr) put(dir + "/max_link_width", max_w);
}

void remove_link(const std::string& dir) {
    unlink((dir + "/current_link_speed").c_str());
    unlink((dir + "/current_link_width").c_str());
    unlink((dir + "/max_link_speed").c_str());
    unlink((dir + "/max_link_width").c_str());
    rmdir(dir.c_str());
}
}  // namespace

int main() {
    CHECK(normalize_pcie_bdf("0000:01:00.0") == "0000:01:00.0");
    CHECK(normalize_pcie_bdf("0000:0A:1F.7") == "0000:0a:1f.7");
    CHECK(normalize_pcie_bdf("").empty());
    CHECK(normalize_pcie_bdf("01:00.0").empty());
    CHECK(normalize_pcie_bdf("../0:01:00.0").empty());
    CHECK(normalize_pcie_bdf("0000:01:00.0/sub").empty());
    CHECK(normalize_pcie_bdf("0000:01:00.0\n").empty());
    CHECK(normalize_pcie_bdf("0000:01:00.8").empty());
    CHECK(normalize_pcie_bdf("0000:0g:00.0").empty());
    CHECK(normalize_pcie_bdf("0000-01-00.0").empty());

    CHECK(normalize_pcie_bdf("0000:01:20.0").empty());
    CHECK(normalize_pcie_bdf("10000:E0:06.0") == "10000:e0:06.0");

    char tmpl[] = "/tmp/pcie_link_test_XXXXXX";
    const char* root = mkdtemp(tmpl);
    CHECK(root != nullptr);
    if (root == nullptr) return 1;
    const std::string r = root;

    const std::string dir = r + "/0000:0a:00.0";
    auto sample = [&] { return pcie_link_line("0000:0A:00.0", r); };
    CHECK(sample().empty());
    write_link(dir, "2.5 GT/s PCIe\n", "16\n", "8.0 GT/s PCIe\n", "16\n");
    CHECK(sample() == "PCIe 0000:0a:00.0 current 2.5 GT/s x16, max 8.0 GT/s x16");
    put(dir + "/current_link_speed", "8.0 GT/s PCIe\n");
    put(dir + "/current_link_width", "8\n");
    CHECK(sample() == "PCIe 0000:0a:00.0 current 8.0 GT/s x8, max 8.0 GT/s x16");
    unlink((dir + "/max_link_width").c_str());
    CHECK(sample() == "PCIe 0000:0a:00.0 current 8.0 GT/s x8");
    for (const char* bad : {"Unknown", "0", "16x", "255", "-1"}) {
        put(dir + "/current_link_width", bad);
        CHECK(sample().empty());
    }
    put(dir + "/current_link_width", "16");
    for (const char* bad : {"Unknown", "0 GT/s", "8 MB/s", "8.0.1 GT/s", "2.5 GT/s junk"}) {
        put(dir + "/current_link_speed", bad);
        CHECK(sample().empty());
    }
    remove_link(dir);
    rmdir(root);
    return failed == 0 ? 0 : 1;
}
