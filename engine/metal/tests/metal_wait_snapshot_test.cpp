// metal/tests/metal_wait_snapshot_test.cpp - standalone host regression test for
// MetalWaitSnapshot::delta_to.  No GPU: plain arithmetic.  Exit 0 = every check passed.
#include "strata/core/metal_wait_snapshot.hpp"

#include <cmath>
#include <cstdio>

using namespace strata::metal_engine;

static int failures = 0;
static void check(bool ok, const char* what) {
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
    failures += !ok;
}

static bool same(const MetalWaitSnapshot& a, const MetalWaitSnapshot& b) {
    return a.stream == b.stream && a.windows == b.windows &&
           std::fabs(a.wait_ms - b.wait_ms) < 1e-9 &&
           std::fabs(a.miss_wait_ms - b.miss_wait_ms) < 1e-9 &&
           std::fabs(a.late_wait_ms - b.late_wait_ms) < 1e-9 &&
           a.miss_wait_cuts == b.miss_wait_cuts && a.late_wait_cuts == b.late_wait_cuts;
}

int main() {
    int stream_a = 0, stream_b = 0;
    const MetalWaitSnapshot s0{&stream_a, 2, 5.5, 4.0, 1.5, 3, 1};
    const MetalWaitSnapshot s1{&stream_a, 5, 12.25, 9.25, 3.0, 6, 3};
    const MetalWaitSnapshot s2{&stream_a, 8, 12.25, 9.25, 3.0, 6, 3};
    const MetalWaitSnapshot s3{&stream_a, 10, 16.0, 12.0, 4.0, 8, 4};

    check(same(s0.delta_to(s1), {&stream_a, 3, 6.75, 5.25, 1.5, 3, 2}), "first request delta");
    check(same(s1.delta_to(s2), {&stream_a, 3, 0.0, 0.0, 0.0, 0, 0}), "zero wait request delta");
    check(same(s2.delta_to(s3), {&stream_a, 2, 3.75, 2.75, 1.0, 2, 1}), "post-zero request delta");

    auto invalid = [](const MetalWaitSnapshot& before, const MetalWaitSnapshot& after, const char* what) {
        check(same(before.delta_to(after), {}), what);
    };

    invalid({nullptr, 1, 1.0, 0.0, 0.0, 0, 0}, s1, "null before stream");
    invalid(s0, {nullptr, 5, 12.25, 9.25, 3.0, 6, 3}, "null after stream");
    invalid({nullptr, 1, 0.0, 0.0, 0.0, 0, 0}, {nullptr, 2, 1.0, 0.0, 0.0, 0, 0}, "both streams null");
    invalid(s0, {&stream_b, 5, 12.25, 9.25, 3.0, 6, 3}, "changed stream identity");
    invalid(s0, {&stream_a, 2, 15.0, 5.0, 2.0, 4, 2}, "unchanged windows");
    invalid(s0, {&stream_a, 1, 15.0, 5.0, 2.0, 4, 2}, "decreased windows");
    invalid(s0, {&stream_a, 5, 5.0, 9.25, 3.0, 6, 3}, "decreased wait_ms");
    invalid(s0, {&stream_a, 5, 22.5, 3.5, 3.0, 6, 3}, "decreased miss_wait_ms");
    invalid(s0, {&stream_a, 5, 12.25, 9.25, 1.0, 6, 3}, "decreased late_wait_ms");
    invalid(s0, {&stream_a, 5, 12.25, 9.25, 3.0, 2, 3}, "decreased miss_wait_cuts");
    invalid(s0, {&stream_a, 5, 12.25, 9.25, 3.0, 6, 0}, "decreased late_wait_cuts");

    return failures ? 1 : 0;
}
