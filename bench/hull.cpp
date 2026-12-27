#include "measure.hpp"
#include "hull.hpp"
#include "../tests/check.hpp"

#include <random>
#include <string>

using sketch::ConvexHull;
using sketch::Pixel;

static void compare_hull(const std::string& name, const std::vector<Pixel>& points,
                         const std::vector<Pixel>& queries) {
    const ConvexHull hull(points);
    const auto vertices = hull.vertices();
    CHECK(std::ranges::equal(vertices, baseline::jarvis(points)));
    CHECK(hull.farthest_pair() == baseline::pairs(vertices));
    for (auto p : queries) CHECK(hull.contains(p) == baseline::edges(vertices, p));

    measure("hull_" + name, {{"jarvis", [&] { keep(baseline::jarvis(points)); }},
                             {"andrew", [&] { keep(ConvexHull(points)); }}});
    measure("diameter_" + name, {{"pairs", [&] { keep(baseline::pairs(vertices)); }},
                                 {"calipers", [&] { keep(hull.farthest_pair()); }}});
    measure("contains_" + name, {{"edges",
                                  [&] {
                                      for (auto p : queries) keep(baseline::edges(vertices, p));
                                  }},
                                 {"fan", [&] {
                                      for (auto p : queries) keep(hull.contains(p));
                                  }}});
}

void measure_hull() {
    std::mt19937 rng(43);
    std::vector<Pixel> cloud(4096), chain, queries(2048);
    auto point = [&] {
        return Pixel{static_cast<int>(rng() % 1025) - 512, static_cast<int>(rng() % 262145)};
    };
    std::ranges::generate(cloud, point);
    std::ranges::generate(queries, point);
    for (int x = -512; x <= 512; ++x) chain.push_back({x, x * x});
    std::ranges::shuffle(chain, rng);
    compare_hull("cloud", cloud, queries);
    compare_hull("chain", chain, queries);
}
