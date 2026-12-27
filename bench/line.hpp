#pragma once

#include <sketch/raster.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <vector>

namespace baseline {

namespace detail {

struct LineSteps {
    std::int64_t major, minor, bias;
    sketch::Pixel advance, carry;
};

inline LineSteps line_steps(sketch::Pixel a, sketch::Pixel b) {
    const auto dx = std::abs(std::int64_t{b.x} - a.x);
    const auto dy = std::abs(std::int64_t{b.y} - a.y);
    const sketch::Pixel x{a.x < b.x ? 1 : -1, 0};
    const sketch::Pixel y{0, a.y < b.y ? 1 : -1};
    // 从右向左走时，恰好半格的点要向起点取整。
    const auto bias = (std::max(dx, dy) - (a.x > b.x)) / 2;
    if (dx >= dy) return {dx, dy, bias, x, y};
    return {dy, dx, bias, y, x};
}

}

inline std::vector<sketch::Pixel> bresenham(sketch::Pixel a, sketch::Pixel b) {
    // 两头换着画也得经过同一个像素，半格的位置尤其容易选错。
    const bool reverse = a.x > b.x;
    if (reverse) std::swap(a, b);

    const auto dx = std::int64_t{b.x} - a.x;
    const auto dy = std::abs(std::int64_t{b.y} - a.y);
    const int step_y = a.y < b.y ? 1 : -1;
    auto error = dx - dy;

    std::vector<sketch::Pixel> pixels;
    pixels.reserve(static_cast<std::size_t>(std::max(dx, dy) + 1));
    for (;;) {
        pixels.push_back(a);
        if (a == b) break;
        const auto twice = 2 * error;
        if (twice >= -dy) {
            error -= dy;
            ++a.x;
        }
        if (twice <= dx) {
            error += dx;
            a.y += step_y;
        }
    }
    if (reverse) std::ranges::reverse(pixels);
    return pixels;
}

inline std::vector<sketch::Pixel> branchless(sketch::Pixel a, sketch::Pixel b) {
    const auto [major, minor, bias, advance, carry] = detail::line_steps(a, b);
    std::vector<sketch::Pixel> pixels(static_cast<std::size_t>(major) + 1);
    pixels[0] = a;
    auto error = bias;
    for (std::size_t i = 1; i < pixels.size(); ++i) {
        error += minor;
        const int take = error >= major;
        error -= take * major;
        a.x += advance.x + take * carry.x;
        a.y += advance.y + take * carry.y;
        pixels[i] = a;
    }
    return pixels;
}

inline std::vector<sketch::Pixel> batch(sketch::Pixel a, sketch::Pixel b) {
    const auto [major, minor, bias, advance, carry] = detail::line_steps(a, b);
    if (major == 0 || major > 65'535) return sketch::line(a, b);

    // 每步多算不到 1 / 2^32，走完这段也差不到下一个像素。
    const auto fixed = [major](std::int64_t n) { return ((n << 32) + major - 1) / major; };
    const auto stride = fixed(minor);
    auto phase = fixed(bias);
    std::vector<sketch::Pixel> pixels(static_cast<std::size_t>(major) + 1);
    for (int i = 0; i <= major; ++i, phase += stride) {
        const int j = static_cast<int>(phase >> 32);
        pixels[static_cast<std::size_t>(i)] = {a.x + i * advance.x + j * carry.x,
                                               a.y + i * advance.y + j * carry.y};
    }
    return pixels;
}

}
