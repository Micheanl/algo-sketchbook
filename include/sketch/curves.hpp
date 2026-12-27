#pragma once

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>
#include <stdexcept>
#include <vector>

namespace sketch {

struct Point {
    double x;
    double y;
    constexpr bool operator==(const Point&) const = default;
};

struct Segment {
    Point a;
    Point b;
    constexpr bool operator==(const Segment&) const = default;
};

struct Rect {
    Point min;
    Point max;
};

struct Cubic {
    Point p0;
    Point p1;
    Point p2;
    Point p3;
};

namespace detail {

inline void check_point(Point p) {
    constexpr double limit = 1e150;
    if (!(std::abs(p.x) <= limit && std::abs(p.y) <= limit)) {
        throw std::invalid_argument("coordinate out of range");
    }
}

inline void check_clip(Segment s, Rect box) {
    check_point(s.a);
    check_point(s.b);
    check_point(box.min);
    check_point(box.max);
    if (box.min.x > box.max.x || box.min.y > box.max.y) {
        throw std::invalid_argument("inverted rectangle");
    }
}

inline double edge_value(double x0, double y0, double x1, double y1, double x) {
    if (x == x0 || y0 == y1) return y0;
    if (x == x1) return y1;
    if (std::abs(x1 - x0) < 1e-150 || std::abs(y1 - y0) < 1e-150) {
        return std::lerp(y0, y1, (x - x0) / (x1 - x0));
    }
    const double product = x0 * y1;
    const double det = std::fma(x1, y0, -product) - std::fma(x0, y1, -product);
    return std::fma(x, y1 - y0, det) / (x1 - x0);
}

inline std::optional<Segment> clip_narrow(Segment s, Rect box) {
    const bool steep = std::abs(s.b.y - s.a.y) > std::abs(s.b.x - s.a.x);
    auto orient = [steep](Point p) { return steep ? Point{p.y, p.x} : p; };
    const auto a = orient(s.a), b = orient(s.b);
    const auto low = orient(box.min), high = orient(box.max);
    auto x_at = [&](double y) { return edge_value(a.y, a.x, b.y, b.x, y); };
    const auto [left, right] = std::minmax({x_at(low.y), x_at(high.y)});
    const double start = std::max({left, low.x, std::min(a.x, b.x)});
    const double end = std::min({right, high.x, std::max(a.x, b.x)});
    if (start > end) return std::nullopt;
    auto at = [&](double x) {
        const double y = edge_value(a.x, a.y, b.x, b.y, x);
        return orient({x, std::clamp(y, low.y, high.y)});
    };
    return a.x < b.x ? Segment{at(start), at(end)} : Segment{at(end), at(start)};
}

inline void check_curve(Cubic c, double tolerance) {
    check_point(c.p0);
    check_point(c.p1);
    check_point(c.p2);
    check_point(c.p3);
    if (!(tolerance > 0 && std::isfinite(tolerance))) {
        throw std::invalid_argument("tolerance must be finite and positive");
    }
}

inline constexpr int max_curve_depth = 20;

inline Point midpoint(Point a, Point b) {
    // 前面已经查过坐标范围了，这里直接相加也不会溢出。
    return {(a.x + b.x) * 0.5, (a.y + b.y) * 0.5};
}

inline double distance_to_segment(Point p, Point a, Point b) {
    const double dx = b.x - a.x;
    const double dy = b.y - a.y;
    const double px = p.x - a.x;
    const double py = p.y - a.y;
    if (px * dx + py * dy <= 0) {
        return std::hypot(px, py);
    }
    if ((p.x - b.x) * dx + (p.y - b.y) * dy >= 0) {
        return std::hypot(p.x - b.x, p.y - b.y);
    }
    const double squared = dx * dx + dy * dy;
    const double length = squared > 0 ? std::sqrt(squared) : std::hypot(dx, dy);
    return std::abs(dx * py - dy * px) / length;
}

}

[[nodiscard]] inline std::optional<Segment> clip(Segment s, Rect box) {
    detail::check_clip(s, box);
    auto clamp = [&](Point p) -> Point {
        return {std::clamp(p.x, box.min.x, box.max.x), std::clamp(p.y, box.min.y, box.max.y)};
    };
    const double dx = s.b.x - s.a.x;
    const double dy = s.b.y - s.a.y;
    if (dx == 0 || dy == 0) {
        if (std::max(s.a.x, s.b.x) < box.min.x || std::min(s.a.x, s.b.x) > box.max.x ||
            std::max(s.a.y, s.b.y) < box.min.y || std::min(s.a.y, s.b.y) > box.max.y) {
            return std::nullopt;
        }
        return Segment{clamp(s.a), clamp(s.b)};
    }

    double enter = 0;
    double leave = 1;
    auto trim = [&](double p, double q) {
        if (p < 0) {
            enter = std::max(enter, q / p);
        } else {
            leave = std::min(leave, q / p);
        }
        return enter <= leave;
    };
    if (!trim(-dx, s.a.x - box.min.x) || !trim(dx, box.max.x - s.a.x) ||
        !trim(-dy, s.a.y - box.min.y) || !trim(dy, box.max.y - s.a.y)) {
        return std::nullopt;
    }
    if (leave - enter <= std::sqrt(std::numeric_limits<double>::epsilon())) {
        // 线太长、框太小，两个交点算出来的进度可能都成了 0.5。
        return detail::clip_narrow(s, box);
    }
    auto at = [&](double t) -> Point {
        return clamp({std::lerp(s.a.x, s.b.x, t), std::lerp(s.a.y, s.b.y, t)});
    };
    return Segment{at(enter), at(leave)};
}

[[nodiscard]] inline std::vector<Point> flatten(Cubic curve, double tolerance) {
    detail::check_curve(curve, tolerance);
    std::vector<Point> points{curve.p0};
    auto split = [&](this auto&& self, Cubic c, int depth) -> void {
        // 哪怕四个点在一条直线上，曲线也可能越过终点再折回来。
        if (detail::distance_to_segment(c.p1, c.p0, c.p3) <= tolerance &&
            detail::distance_to_segment(c.p2, c.p0, c.p3) <= tolerance) {
            points.push_back(c.p3);
            return;
        }
        if (depth == detail::max_curve_depth) {
            throw std::length_error("Bezier subdivision limit reached");
        }
        const Point a = detail::midpoint(c.p0, c.p1);
        const Point b = detail::midpoint(c.p1, c.p2);
        const Point c2 = detail::midpoint(c.p2, c.p3);
        const Point left = detail::midpoint(a, b);
        const Point right = detail::midpoint(b, c2);
        const Point center = detail::midpoint(left, right);
        self({c.p0, a, left, center}, depth + 1);
        self({center, right, c2, c.p3}, depth + 1);
    };
    split(curve, 0);
    return points;
}

}
