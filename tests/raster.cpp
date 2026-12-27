#include <sketch/raster.hpp>

#include "../bench/raster.hpp"
#include "check.hpp"

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <vector>

using sketch::Pixel;

void check_lines() {
    CHECK(sketch::line({2, 3}, {2, 3}) == std::vector<Pixel>{{2, 3}});
    CHECK(sketch::line({0, 0}, {2, 1}) == std::vector<Pixel>{{0, 0}, {1, 1}, {2, 1}});
    CHECK(sketch::line({1, -2}, {0, 0}) == std::vector<Pixel>{{1, -2}, {1, -1}, {0, 0}});

    const Pixel a{-3, 4};
    for (int x = -24; x <= 24; ++x) {
        for (int y = -24; y <= 24; ++y) {
            const Pixel b{a.x + x, a.y + y};
            auto pixels = sketch::line(a, b);
            CHECK(pixels == baseline::line(a, b));
            std::ranges::reverse(pixels);
            CHECK(pixels == sketch::line(b, a));
        }
    }
}

void check_triangles() {
    CHECK(sketch::triangle({0, 0}, {1, 2}, {2, 4}).empty());
    CHECK(sketch::triangle({0, 0}, {3, 0}, {0, 3}) == std::vector<Pixel>{{0, 0}, {1, 0}, {0, 1}});
    CHECK(sketch::triangle({3, 3}, {3, 0}, {0, 3}) ==
          std::vector<Pixel>{{2, 0}, {1, 1}, {2, 1}, {0, 2}, {1, 2}, {2, 2}});

    std::vector<Pixel> points;
    for (int y = -2; y <= 2; ++y)
        for (int x = -2; x <= 2; ++x) points.push_back({x, y});

    for (Pixel a : points)
        for (Pixel b : points)
            for (Pixel c : points) CHECK(sketch::triangle(a, b, c) == baseline::triangle(a, b, c));
}

void check_extremes() {
    constexpr int low = std::numeric_limits<int>::min();
    constexpr int high = std::numeric_limits<int>::max();
    for (const int origin : {low, high - 4}) {
        const Pixel a{origin, origin + 4};
        const Pixel b{origin + 4, origin + 1};
        const Pixel c{origin + 2, origin};
        CHECK(sketch::line(b, a) == baseline::line(b, a));
        CHECK(sketch::triangle(a, b, c) == baseline::triangle(a, b, c));
    }

    CHECK(sketch::triangle({0, 0}, {0, 1 << 30}, {0, 1}).empty());
    try {
        sketch::triangle({0, low}, {0, high}, {0, 1});
        CHECK(false);
    } catch (const std::out_of_range&) {
    }
    CHECK(sketch::triangle({0, 0}, {1 << 30, 0}, {1, 0}).empty());
    try {
        sketch::triangle({low, 0}, {high, 0}, {1, 0});
        CHECK(false);
    } catch (const std::out_of_range&) {
    }
}

int main() {
    check_lines();
    check_triangles();
    check_extremes();
}
