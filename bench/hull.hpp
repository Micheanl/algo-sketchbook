#pragma once

#include <sketch/hull.hpp>

#include <array>
#include <tuple>

namespace baseline {

namespace hull_detail {

using sketch::Pixel;

inline bool before(Pixel p, Pixel q) { return std::tie(p.x, p.y) < std::tie(q.x, q.y); }

inline std::int64_t side(Pixel a, Pixel b, Pixel p) {
    return std::int64_t{a.x} * (b.y - p.y) + std::int64_t{b.x} * (p.y - a.y) +
           std::int64_t{p.x} * (a.y - b.y);
}

inline std::int64_t squared(Pixel p, Pixel q) {
    const std::int64_t dx = p.x - q.x, dy = p.y - q.y;
    return dx * dx + dy * dy;
}

}

inline std::vector<sketch::Pixel> jarvis(std::span<const sketch::Pixel> points) {
    using namespace hull_detail;
    if (points.empty()) return {};
    auto current = std::ranges::min(points, before);
    std::vector<Pixel> result;
    do {
        result.push_back(current);
        auto next = current;
        for (auto p : points) {
            const auto area = side(current, next, p);
            if (area < 0 || (area == 0 && squared(current, p) > squared(current, next))) next = p;
        }
        current = next;
    } while (current != result.front());
    return result;
}

inline std::optional<sketch::Diameter> pairs(std::span<const sketch::Pixel> points) {
    using namespace hull_detail;
    if (points.empty()) return std::nullopt;
    sketch::Diameter best{points.front(), points.front(), 0};
    auto order = [](Pixel a, Pixel b) { return std::array{a.x, a.y, b.x, b.y}; };
    for (std::size_t i = 0; i < points.size(); ++i) {
        for (std::size_t j = i + 1; j < points.size(); ++j) {
            auto d = squared(points[i], points[j]);
            if (d < best.squared) continue;
            auto [a, b] = std::minmax(points[i], points[j], before);
            if (d > best.squared || order(a, b) < order(best.a, best.b)) best = {a, b, d};
        }
    }
    return best;
}

inline bool edges(std::span<const sketch::Pixel> hull, sketch::Pixel p) {
    using namespace hull_detail;
    if (hull.empty()) return false;
    if (hull.size() == 1) return p == hull.front();
    if (hull.size() == 2) {
        auto between = [](int a, int b, int v) { return std::min(a, b) <= v && v <= std::max(a, b); };
        const auto a = hull[0], b = hull[1];
        return side(a, b, p) == 0 && between(a.x, b.x, p.x) && between(a.y, b.y, p.y);
    }
    auto prev = hull.back();
    for (auto q : hull) {
        if (side(prev, q, p) < 0) return false;
        prev = q;
    }
    return true;
}

}
