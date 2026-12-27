#pragma once

#include <sketch/curves.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <vector>

namespace baseline {

[[nodiscard]] inline std::optional<sketch::Segment> clip(sketch::Segment s, sketch::Rect box) {
    sketch::detail::check_clip(s, box);
    enum Edge { left = 1, right = 2, top = 4, bottom = 8 };
    auto code = [&](sketch::Point p) {
        return (p.x < box.min.x ? left : 0) | (p.x > box.max.x ? right : 0) |
               (p.y < box.min.y ? top : 0) | (p.y > box.max.y ? bottom : 0);
    };
    auto cut = [&](int sides) -> sketch::Point {
        const auto [a, b] = s;
        if (sides & (left | right)) {
            const double x = sides & left ? box.min.x : box.max.x;
            return {x, sketch::detail::edge_value(a.x, a.y, b.x, b.y, x)};
        }
        const double y = sides & top ? box.min.y : box.max.y;
        return {sketch::detail::edge_value(a.y, a.x, b.y, b.x, y), y};
    };

    auto [a, b] = s;
    int first = code(a);
    int last = code(b);
    for (int i = 0; i < 4 && (first | last); ++i) {
        if (first & last) {
            return std::nullopt;
        }
        if (first) {
            a = cut(first);
            first = code(a);
        } else {
            b = cut(last);
            last = code(b);
        }
    }
    if (first | last) {
        return std::nullopt;
    }
    return sketch::Segment{a, b};
}

[[nodiscard]] inline std::vector<sketch::Point> flatten(sketch::Cubic c, double tolerance) {
    using sketch::Point;
    sketch::detail::check_curve(c, tolerance);

    auto second_difference = [](Point a, Point b, Point d) {
        return std::hypot((d.x - b.x) - (b.x - a.x), (d.y - b.y) - (b.y - a.y));
    };
    const double max_second_derivative =
        6 * std::max(second_difference(c.p0, c.p1, c.p2), second_difference(c.p1, c.p2, c.p3));
    double error_bound = max_second_derivative / 8;
    std::size_t segments = 1;
    while (error_bound > tolerance) {
        if (segments == (std::size_t{1} << sketch::detail::max_curve_depth)) {
            throw std::length_error("Bezier subdivision limit reached");
        }
        segments *= 2;
        error_bound /= 4;
    }

    std::vector<Point> points;
    points.reserve(segments + 1);
    points.push_back(c.p0);
    for (std::size_t i = 1; i < segments; ++i) {
        const double t = static_cast<double>(i) / static_cast<double>(segments);
        auto blend = [&](Point a, Point b) -> Point {
            return {std::lerp(a.x, b.x, t), std::lerp(a.y, b.y, t)};
        };
        const Point a = blend(c.p0, c.p1);
        const Point b = blend(c.p1, c.p2);
        const Point d = blend(c.p2, c.p3);
        points.push_back(blend(blend(a, b), blend(b, d)));
    }
    points.push_back(c.p3);
    return points;
}

}
