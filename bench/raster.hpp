#pragma once

#include <sketch/raster.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <utility>
#include <vector>

namespace baseline {

inline std::vector<sketch::Pixel> line(sketch::Pixel a, sketch::Pixel b) {
    if (a == b) return {a};
    const bool reverse = a.x > b.x;
    if (reverse) std::swap(a, b);

    const auto dx = std::int64_t{b.x} - a.x;
    const auto dy = std::abs(std::int64_t{b.y} - a.y);
    const int step_y = a.y < b.y ? 1 : -1;
    const auto steps = static_cast<std::uint64_t>(std::max(dx, dy));

    std::vector<sketch::Pixel> pixels;
    pixels.reserve(static_cast<std::size_t>(steps + 1));
    for (std::uint64_t i = 0; i <= steps; ++i) {
        const auto interpolate = [&](std::int64_t distance) {
            const auto product = i * static_cast<std::uint64_t>(distance);
            return static_cast<std::int64_t>((product + steps / 2) / steps);
        };
        pixels.push_back({static_cast<int>(a.x + interpolate(dx)),
                          static_cast<int>(a.y + step_y * interpolate(dy))});
    }
    if (reverse) std::ranges::reverse(pixels);
    return pixels;
}

inline std::vector<sketch::Pixel> triangle(sketch::Pixel a, sketch::Pixel b, sketch::Pixel c) {
    const auto area2 = sketch::detail::triangle_area2(a, b, c);
    if (area2 == 0) return {};
    if (area2 < 0) std::swap(b, c);

    const auto inside = [](sketch::Pixel p, sketch::Pixel q, int x, int y) {
        const auto dx = std::int64_t{q.x} - p.x;
        const auto dy = std::int64_t{q.y} - p.y;
        const auto sx = 2 * (std::int64_t{x} - p.x) + 1;
        const auto sy = 2 * (std::int64_t{y} - p.y) + 1;
        const auto edge = dx * sy - dy * sx;
        const bool top_left = dy < 0 || (dy == 0 && dx > 0);
        return edge > 0 || (edge == 0 && top_left);
    };

    const auto [left, right] = std::minmax({a.x, b.x, c.x});
    const auto [top, bottom] = std::minmax({a.y, b.y, c.y});
    std::vector<sketch::Pixel> pixels;
    pixels.reserve(static_cast<std::size_t>(std::abs(area2) / 2));
    for (int y = top; y < bottom; ++y) {
        for (int x = left; x < right; ++x) {
            if (inside(a, b, x, y) && inside(b, c, x, y) && inside(c, a, x, y))
                pixels.push_back({x, y});
        }
    }
    return pixels;
}

}
