#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <stdexcept>
#include <utility>
#include <vector>

namespace sketch {

struct Pixel {
    int x;
    int y;
    constexpr bool operator==(const Pixel&) const = default;
};

inline std::vector<Pixel> line(Pixel a, Pixel b) {
    // 两头换着画也得经过同一个像素，半格的位置尤其容易选错。
    const bool reverse = a.x > b.x;
    if (reverse) std::swap(a, b);

    const auto dx = std::int64_t{b.x} - a.x;
    const auto dy = std::abs(std::int64_t{b.y} - a.y);
    const int step_y = a.y < b.y ? 1 : -1;
    auto error = dx - dy;

    std::vector<Pixel> pixels;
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

namespace detail {

inline std::int64_t triangle_area2(Pixel a, Pixel b, Pixel c) {
    const auto [left, right] = std::minmax({a.x, b.x, c.x});
    const auto [top, bottom] = std::minmax({a.y, b.y, c.y});
    constexpr auto limit = std::int64_t{1} << 30;
    if (std::int64_t{right} - left > limit || std::int64_t{bottom} - top > limit)
        throw std::out_of_range("triangle span exceeds 2^30");

    return (std::int64_t{b.x} - a.x) * (std::int64_t{c.y} - a.y) -
           (std::int64_t{b.y} - a.y) * (std::int64_t{c.x} - a.x);
}

}

inline std::vector<Pixel> triangle(Pixel a, Pixel b, Pixel c) {
    const auto area2 = detail::triangle_area2(a, b, c);
    if (area2 == 0) return {};

    std::array vertices{a, b, c};
    std::ranges::sort(vertices, {}, &Pixel::y);
    const auto [top, middle, bottom] = vertices;

    const auto boundary = [](Pixel p, Pixel q, int y) {
        const auto dx = std::int64_t{q.x} - p.x;
        const auto dy = std::int64_t{q.y} - p.y;
        const auto numerator = dx * (2 * (std::int64_t{y} - p.y) + 1) - dy;
        const auto denominator = 2 * dy;
        // 负数做整数除法会往零靠，这时已经是向上取整了。
        const auto offset = numerator / denominator + (numerator % denominator > 0);
        return static_cast<int>(p.x + offset);
    };

    std::vector<Pixel> pixels;
    pixels.reserve(static_cast<std::size_t>(std::abs(area2) / 2));
    const auto fill = [&](Pixel p, Pixel q) {
        for (int y = p.y; y < q.y; ++y) {
            const auto [left, right] = std::minmax({boundary(top, bottom, y), boundary(p, q, y)});
            for (int x = left; x < right; ++x) pixels.push_back({x, y});
        }
    };
    fill(top, middle);
    fill(middle, bottom);
    return pixels;
}

}
