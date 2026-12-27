#include <sketch/curves.hpp>

#include "../bench/curves.hpp"
#include "check.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <ranges>
#include <stdexcept>
#include <vector>

namespace {

using sketch::clip;
using sketch::Cubic;
using sketch::flatten;
using sketch::Point;
using sketch::Rect;
using sketch::Segment;

bool near(Point p, Point q) { return std::hypot(p.x - q.x, p.y - q.y) < 1e-12; }

template <class Exception> void expect_throw(auto operation) {
    try {
        operation();
        CHECK(false);
    } catch (const Exception&) {
    }
}

void check_clipping() {
    constexpr Rect box{{-1, -1}, {1, 1}};
    CHECK(clip({{-2, 0}, {2, 0}}, box) == Segment{{-1, 0}, {1, 0}});
    CHECK(clip({{1, 2}, {1, -2}}, box) == Segment{{1, 1}, {1, -1}});
    CHECK(clip({{0, 0}, {0, 0}}, box) == Segment{{0, 0}, {0, 0}});
    CHECK(clip({{0, 2}, {2, 0}}, box) == Segment{{1, 1}, {1, 1}});
    CHECK(!clip({{-2, 2}, {2, 2}}, box));
    CHECK(!clip({{0, 3}, {3, 0}}, box));
    for (auto cut : {clip, baseline::clip}) {
        CHECK(cut({{-1e16, 0}, {1e16, 0}}, box) == Segment{{-1, 0}, {1, 0}});
        CHECK(cut({{0, 1e16}, {0, -1e16}}, box) == Segment{{0, 1}, {0, -1}});
        CHECK(cut({{-1e16, -1e16}, {1e16, 1e16}}, box) == Segment{{-1, -1}, {1, 1}});
        CHECK(cut({{1e16, -2e16}, {-1e16, 2e16}}, box) == Segment{{0.5, -1}, {-0.5, 1}});
        CHECK(!cut({{-1e16, -1e16}, {1e16, 1e16}}, {{0, 1}, {0.5, 2}}));
        const auto small =
            cut({{-1e-200, -1e-200}, {1e-200, 1e-200}}, {{-1e-201, -2e-201}, {1e-201, 2e-201}});
        CHECK(small && std::abs(small->a.y + 1e-201) < 1e-214);
        CHECK(std::abs(small->b.y - 1e-201) < 1e-214);
        expect_throw<std::invalid_argument>([&] { (void)cut({{0, 0}, {1, 1}}, {{2, 2}, {1, 1}}); });
        expect_throw<std::invalid_argument>(
            [&] { (void)cut({{0, 0}, {1, std::numeric_limits<double>::infinity()}}, box); });
    }

    std::vector<Point> grid;
    for (int i = -3; i <= 3; ++i) {
        for (int j = -3; j <= 3; ++j) {
            grid.emplace_back(i, j);
        }
    }
    for (Rect area : {box, Rect{{0, 0}, {1, 2}}, Rect{{0, 0}, {0, 2}}, Rect{{1, 1}, {1, 1}}}) {
        for (Point a : grid) {
            for (Point b : grid) {
                const auto actual = clip({a, b}, area);
                const auto expected = baseline::clip({a, b}, area);
                CHECK(actual.has_value() == expected.has_value());
                if (actual) {
                    CHECK(near(actual->a, expected->a));
                    CHECK(near(actual->b, expected->b));
                    CHECK(clip(*actual, area) == actual);
                }
            }
        }
    }
}

Point evaluate(Cubic c, double t) {
    const double u = 1 - t;
    auto value = [&](double a, double b, double d, double e) {
        return u * u * u * a + 3 * u * u * t * b + 3 * u * t * t * d + t * t * t * e;
    };
    return {value(c.p0.x, c.p1.x, c.p2.x, c.p3.x), value(c.p0.y, c.p1.y, c.p2.y, c.p3.y)};
}

double distance(Point p, Point a, Point b) {
    const double x = b.x - a.x;
    const double y = b.y - a.y;
    const double length2 = x * x + y * y;
    const double dot = (p.x - a.x) * x + (p.y - a.y) * y;
    const double t = length2 == 0 ? 0 : std::clamp(dot / length2, 0., 1.);
    return std::hypot(p.x - (a.x + t * x), p.y - (a.y + t * y));
}

void check_flattening(auto approximate) {
    constexpr Cubic line{{1, 1}, {2, 2}, {3, 3}, {4, 4}};
    constexpr Cubic point{{1, 1}, {1, 1}, {1, 1}, {1, 1}};
    constexpr Cubic backtrack{{0, 0}, {12, 0}, {-12, 0}, {1, 0}};
    constexpr Cubic arch{{0, 0}, {0, 10}, {10, 10}, {10, 0}};
    constexpr Cubic loop{{0, 0}, {4, 8}, {-4, 8}, {0, 0}};
    CHECK(approximate(line, 0.01) == std::vector<Point>{line.p0, line.p3});
    CHECK(approximate(point, 0.01) == std::vector<Point>{point.p0, point.p3});
    CHECK(approximate(backtrack, 0.01).size() > 2);
    CHECK(approximate(arch, 0.1).size() < approximate(arch, 0.01).size());

    constexpr Cubic s_curve{{0, 0}, {0, 800}, {1000, -800}, {1000, 0}};
    constexpr Cubic straight{{0, 0}, {1, 1}, {10, 10}, {1000, 1000}};
    for (Cubic c : {line, point, backtrack, arch, loop, s_curve, straight}) {
        for (double tolerance : {0.5, 0.1, 0.01, 0.001}) {
            const auto vertices = approximate(c, tolerance);
            CHECK(vertices.size() >= 2);
            CHECK(vertices.front() == c.p0);
            CHECK(vertices.back() == c.p3);
            for (int i = 0; i <= 512; ++i) {
                const Point p = evaluate(c, i / 512.);
                double error = std::numeric_limits<double>::infinity();
                for (auto [a, b] : vertices | std::views::pairwise) {
                    error = std::min(error, distance(p, a, b));
                }
                CHECK(error <= tolerance + 1e-12);
            }
        }
    }

    for (double tolerance : {0., -1., std::numeric_limits<double>::quiet_NaN()}) {
        expect_throw<std::invalid_argument>([&] { (void)approximate(arch, tolerance); });
    }
    expect_throw<std::length_error>([&] { (void)approximate(arch, 1e-30); });
    expect_throw<std::invalid_argument>([&] { (void)approximate({{1e151, 0}, {}, {}, {}}, 0.1); });
}

}

int main() {
    check_clipping();
    check_flattening(flatten);
    check_flattening(baseline::flatten);
}
