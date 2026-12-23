// SPDX-License-Identifier: MIT
#pragma once

#include <algorithm>
#include <cstdint>

namespace strata::glimmer {

struct LetterboxRect {
    int width, height, left, top;
};

// Fit a decoded image into the square patch grid. Round the short edge to
// the nearest pixel and keep at least one row or column for narrow strips.
inline constexpr LetterboxRect vision_letterbox(int width, int height, int side) {
    const int longest = std::max(width, height);
    const auto fit = [=](int edge) {
        return std::max(1, static_cast<int>((int64_t{edge} * side + longest / 2) / longest));
    };
    const int w = fit(width), h = fit(height);
    return {w, h, (side - w) / 2, (side - h) / 2};
}

} // namespace strata::glimmer
