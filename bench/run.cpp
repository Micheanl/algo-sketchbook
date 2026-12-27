#include "measure.hpp"
#include "curves.hpp"
#include "line.hpp"
#include "profile.hpp"
#include "raster.hpp"
#include "route.hpp"
#include "sequence.hpp"
#include "../tests/check.hpp"
#include <sketch/profile.hpp>
#include <sketch/sequence.hpp>

#include <random>
#include <string>

using namespace sketch;

void sequences(std::mt19937& rng) {
    auto word = [&](int n) {
        std::string s;
        while (n-- > 0) s += static_cast<char>('a' + rng() % 26);
        return s;
    };
    auto search = [](auto name, const std::string& text, const std::string& pattern) {
        CHECK(baseline::find_all(text, pattern) == kmp_find_all(text, pattern));
        measure(name, {{"naive", [&] { keep(baseline::find_all(text, pattern)); }},
                       {"kmp", [&] { keep(kmp_find_all(text, pattern)); }}});
    };
    const auto text = word(131072);
    search("search_short", text, text.substr(777, 8));
    search("search_repeated", std::string(131072, 'a'), std::string(16383, 'a') + 'b');
    for (int n : {32, 8192}) {
        std::vector<int> values;
        for (int i = 0; i < n; ++i) values.push_back(static_cast<int>(rng() % 100000));
        CHECK(baseline::lis_indices(values) == lis_indices(values));
        measure(n == 32 ? "lis_32" : "lis_8192",
                {{"quadratic", [&] { keep(baseline::lis_indices(values)); }},
                 {"tails", [&] { keep(lis_indices(values)); }}});
    }
    const auto a = word(1024), b = word(1024);
    CHECK(baseline::levenshtein_distance(a, b) == levenshtein_distance(a, b));
    measure("edit_1024", {{"matrix", [&] { keep(baseline::levenshtein_distance(a, b)); }},
                          {"row", [&] { keep(levenshtein_distance(a, b)); }}});
}

void raster() {
    auto lines = [](auto name, Pixel a, Pixel b) {
        const auto reference = baseline::line(a, b);
        CHECK(reference == line(a, b) && reference == baseline::bresenham(a, b));
        CHECK(reference == baseline::branchless(a, b) && reference == baseline::batch(a, b));
        measure(name, {{"interpolate", [&] { keep(baseline::line(a, b)); }},
                       {"bresenham", [&] { keep(baseline::bresenham(a, b)); }},
                       {"dda", [&] { keep(line(a, b)); }},
                       {"branchless", [&] { keep(baseline::branchless(a, b)); }},
                       {"fixed", [&] { keep(baseline::batch(a, b)); }}});
    };
    lines("line_16", {16, 6}, {0, 0});
    lines("line_4096", {0, 0}, {4096, 1703});
    auto triangles = [](auto name, Pixel a, Pixel b, Pixel c) {
        CHECK(baseline::triangle(a, b, c) == triangle(a, b, c));
        measure(name, {{"edge", [&] { keep(baseline::triangle(a, b, c)); }},
                       {"scan", [&] { keep(triangle(a, b, c)); }}});
    };
    triangles("triangle_wide", {0, 0}, {768, 70}, {259, 512});
    triangles("triangle_thin", {0, 0}, {2048, 2048}, {2048, 2046});
}

void curves(std::mt19937& rng) {
    std::vector<Segment> segments;
    auto point = [&]() -> Point { return {double(rng() % 1024), double(rng() % 1024)}; };
    constexpr Rect box{{256, 256}, {768, 768}};
    for (int i = 0; i < 4096; ++i) {
        const Segment s{point(), point()};
        const auto a = baseline::clip(s, box);
        const auto b = clip(s, box);
        CHECK(a.has_value() == b.has_value());
        if (a) {
            CHECK(std::hypot(a->a.x - b->a.x, a->a.y - b->a.y) < 1e-9);
            CHECK(std::hypot(a->b.x - b->b.x, a->b.y - b->b.y) < 1e-9);
        }
        segments.push_back(s);
    }
    measure("clip_4096", {{"cohen",
                           [&] {
                               for (auto s : segments) keep(baseline::clip(s, box));
                           }},
                          {"liang", [&] {
                               for (auto s : segments) keep(clip(s, box));
                           }}});
    auto curve = [](auto name, Cubic c) {
        constexpr double tol = 0.1;
        measure(name, {{"uniform", [&] { keep(baseline::flatten(c, tol)); }},
                       {"adaptive", [&] { keep(flatten(c, tol)); }}});
    };
    curve("cubic_s", {{0, 0}, {0, 800}, {1000, -800}, {1000, 0}});
    curve("cubic_straight", {{0, 0}, {1, 1}, {10, 10}, {1000, 1000}});
}

void profiles(std::mt19937& rng) {
    std::vector<int> noise, ramp;
    for (int i = 0; i < 2048; ++i) {
        noise.push_back(static_cast<int>(rng() % 300));
        ramp.push_back(i + static_cast<int>(rng() % 5));
    }
    auto compare = [](auto name, const auto& samples) {
        CHECK(baseline::simplify(samples, 4) == simplify(samples, 4));
        measure(name, {{"rescan", [&] { keep(baseline::simplify(samples, 4)); }},
                       {"slope", [&] { keep(simplify(samples, 4)); }}});
    };
    compare("profile_noise", noise);
    compare("profile_ramp", ramp);
}

void routing(std::mt19937& rng) {
    std::vector<std::string> map(160, std::string(160, '.'));
    const Pixel a{0, 0}, b{159, 159};
    auto run = [&](auto name) {
        const auto reference = baseline::route(map, a, b);
        const auto astar = route(map, a, b);
        const auto dijkstra = baseline::two_axes(map, a, b);
        CHECK(reference && astar && dijkstra);
        CHECK(astar->cost == reference->cost && dijkstra->cost == reference->cost);
        measure(name, {{"dijkstra4", [&] { keep(baseline::route(map, a, b)); }},
                       {"dijkstra2", [&] { keep(baseline::two_axes(map, a, b)); }},
                       {"astar2", [&] { keep(route(map, a, b)); }}});
    };
    run("route_open");
    for (auto& row : map) {
        for (auto& cell : row)
            if (rng() % 5 == 0) cell = '#';
        row.front() = '.';
    }
    map.back().assign(160, '.');
    run("route_walls");
}

int main() {
    header();
    std::mt19937 rng(42);
    sequences(rng);
    raster();
    curves(rng);
    profiles(rng);
    routing(rng);
}
