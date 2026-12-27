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
    const auto dx = std::abs(std::int64_t{b.x} - a.x), dy = std::abs(std::int64_t{b.y} - a.y);
    const int sx = a.x < b.x ? 1 : -1, sy = a.y < b.y ? 1 : -1;
    // 正着画和倒着画要选中同一个点。刚好半格时，往左走就少算一点。
    auto error = (std::max(dx, dy) - (a.x > b.x)) / 2;
    std::vector<Pixel> pixels(static_cast<std::size_t>(std::max(dx, dy)) + 1);
    pixels[0] = a;
    for (std::size_t i = 1; i < pixels.size(); ++i) {
        error += std::min(dx, dy);
        if (error >= std::max(dx, dy)) {
            error -= std::max(dx, dy);
            a.x += sx;
            a.y += sy;
        } else if (dx > dy)
            a.x += sx;
        else
            a.y += sy;
        pixels[i] = a;
    }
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
