#include <sketch/hull.hpp>

#include "../bench/hull.hpp"
#include "check.hpp"

#include <limits>
#include <random>

using namespace sketch;
using Points = std::vector<Pixel>;

void compare(const Points& points, const Points& queries) {
    const ConvexHull hull(points);
    const auto expected = baseline::jarvis(points);
    CHECK(std::ranges::equal(hull.vertices(), expected));
    CHECK(hull.farthest_pair() == baseline::pairs(points));
    for (auto p : points) CHECK(hull.contains(p));
    for (auto p : queries) CHECK(hull.contains(p) == baseline::edges(expected, p));
}

void examples() {
    const ConvexHull empty({});
    CHECK(empty.vertices().empty() && !empty.contains({0, 0}) && !empty.farthest_pair());
    const ConvexHull single(Points{{3, 4}, {3, 4}});
    CHECK(single.farthest_pair() == Diameter{{3, 4}, {3, 4}, 0});
    CHECK(single.contains({3, 4}) && !single.contains({3, 5}));

    const ConvexHull line(Points{{0, 2}, {0, -3}, {0, 0}, {0, 2}});
    CHECK(std::ranges::equal(line.vertices(), Points{{0, -3}, {0, 2}}));
    CHECK(line.contains({0, -1}) && !line.contains({0, 3}) && !line.contains({1, 0}));

    const Points square{{0, 0}, {4, 0}, {4, 4}, {0, 4}};
    const ConvexHull box(Points{{4, 4}, {1, 0}, {0, 4}, {0, 0}, {4, 0}, {0, 4}, {1, 1}});
    CHECK(std::ranges::equal(box.vertices(), square));
    CHECK(box.farthest_pair() == Diameter{{0, 0}, {4, 4}, 32});
    CHECK(box.contains({0, 0}) && box.contains({2, 2}) && box.contains({4, 3}));
    CHECK(!box.contains({5, 0}) && !box.contains({0, 5}) && !box.contains({5, 5}));
}

void limits() {
    constexpr int n = 1'000'000'000;
    const Points corners{{-n, -n}, {n, -n}, {n, n}, {-n, n}};
    compare(corners, {{0, 0}, {-n, 1}});
    const ConvexHull hull(corners);
    CHECK(hull.farthest_pair() == Diameter{{-n, -n}, {n, n}, 8'000'000'000'000'000'000LL});
    const Points thin{{0, 0}, {n - 1, n - 2}, {n, n - 1}};
    const ConvexHull sliver(thin);
    CHECK(std::ranges::equal(sliver.vertices(), thin));
    compare(thin, {{1, 1}, {1, 0}});
    for (const int x :
         {-n - 1, n + 1, std::numeric_limits<int>::min(), std::numeric_limits<int>::max()}) {
        for (auto p : {Pixel{x, 0}, Pixel{0, x}}) {
            try {
                ConvexHull invalid(Points{p});
                CHECK(false);
            } catch (const std::out_of_range&) {
            }
            try {
                hull.contains(p);
                CHECK(false);
            } catch (const std::out_of_range&) {
            }
        }
    }
}

int main() {
    examples();
    limits();
    Points queries;
    for (int x = -3; x <= 3; ++x)
        for (int y = -3; y <= 3; ++y) queries.push_back({x, y});
    for (int mask = 0; mask < 512; ++mask) {
        Points points;
        for (int i = 0; i < 9; ++i)
            if (mask & (1 << i)) points.push_back({2 * (i % 3 - 1), 2 * (i / 3 - 1)});
        compare(points, queries);
    }

    std::mt19937 rng(7949);
    for (int run = 0; run < 500; ++run) {
        const int bound = run % 2 ? 8 : 1'000'000'000;
        std::uniform_int_distribution<int> xy(-bound, bound);
        auto random_point = [&] { return Pixel{xy(rng), xy(rng)}; };
        Points points(rng() % 80);
        std::ranges::generate(points, random_point);
        std::ranges::generate(queries, random_point);
        compare(points, queries);
    }
}
