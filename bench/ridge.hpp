#pragma once

#include <sketch/ridge.hpp>

#include <cstdlib>
#include <limits>

namespace baseline {

inline sketch::Ridge bright_ridge(sketch::GrayImage image, std::size_t radius, std::uint16_t move_fee) {
    const auto [w, h, pixels] = image;
    std::vector<std::int64_t> prev(w), next(w);
    std::vector<std::uint32_t> parent((h - 1) * w);
    for (std::size_t x = 0; x < w; ++x) prev[x] = pixels[x];
    for (std::size_t y = 1; y < h; ++y) {
        for (std::size_t x = 0; x < w; ++x) {
            const auto first = x - std::min(radius, x), last = x + std::min(radius, w - 1 - x);
            auto best = std::numeric_limits<std::int64_t>::min();
            for (auto t = first; t <= last; ++t) {
                const auto distance =
                    std::abs(static_cast<std::int64_t>(x) - static_cast<std::int64_t>(t));
                const auto value = prev[t] - move_fee * distance;
                if (value > best) {
                    best = value;
                    parent[(y - 1) * w + x] = static_cast<std::uint32_t>(t);
                }
            }
            next[x] = best + image[x, y];
        }
        prev.swap(next);
    }
    std::size_t end = 0;
    for (std::size_t x = 1; x < w; ++x)
        if (prev[x] > prev[end]) end = x;
    sketch::Ridge result{prev[end], {}};
    result.columns.reserve(h);
    result.columns.push_back(end);
    for (auto y = h - 1; y > 0; --y) {
        end = parent[(y - 1) * w + end];
        result.columns.push_back(end);
    }
    std::ranges::reverse(result.columns);
    return result;
}

}
