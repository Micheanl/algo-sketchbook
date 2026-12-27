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

template <bool Branchless> inline std::vector<sketch::Pixel> walk(sketch::Pixel a, sketch::Pixel b) {
    const auto [major, minor, bias, advance, carry] = line_steps(a, b);
    std::vector<sketch::Pixel> pixels(static_cast<std::size_t>(major) + 1);
    pixels[0] = a;
    auto error = bias;
    for (std::size_t i = 1; i < pixels.size(); ++i) {
        a.x += advance.x;
        a.y += advance.y;
        error += minor;
        if constexpr (Branchless) {
            const int take = error >= major;
            error -= take * major;
            a.x += take * carry.x;
            a.y += take * carry.y;
        } else if (error >= major) {
            error -= major;
            a.x += carry.x;
            a.y += carry.y;
        }
        pixels[i] = a;
    }
    return pixels;
}

}

inline std::vector<sketch::Pixel> dda(sketch::Pixel a, sketch::Pixel b) {
    return detail::walk<false>(a, b);
}

inline std::vector<sketch::Pixel> branchless(sketch::Pixel a, sketch::Pixel b) {
    return detail::walk<true>(a, b);
}

inline std::vector<sketch::Pixel> batch(sketch::Pixel a, sketch::Pixel b) {
    const auto [major, minor, bias, advance, carry] = detail::line_steps(a, b);
    if (major == 0 || major > 65'535) return dda(a, b);

    // 定点步幅和初值向上取整，总误差小于 (major + 1) / 2^32，不足 1 / major。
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
