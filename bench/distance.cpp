#include "measure.hpp"
#include "distance.hpp"
#include "../tests/check.hpp"

#include <random>
#include <string>
#include <vector>

void measure_distance() {
    std::mt19937 rng(173);
    std::vector<std::string> sparse(64, std::string(96, '.')), dense = sparse;
    for (auto& row : sparse)
        for (auto& p : row)
            if (rng() % 256 == 0) p = '#';
    for (auto& row : dense)
        for (auto& p : row)
            if (rng() % 4 == 0) p = '#';
    auto distances = [](auto name, sketch::PixelMask mask) {
        CHECK(baseline::squared_distances(mask) == sketch::squared_distances(mask));
        measure(name, {{"brute", [&] { keep(baseline::squared_distances(mask)); }},
                       {"envelope", [&] { keep(sketch::squared_distances(mask)); }}});
    };
    distances("distance_sparse", sparse);
    distances("distance_dense", dense);

    auto stamp = [&](auto name, sketch::Pixel first, sketch::Pixel last) {
        const sketch::Pixel anchor{48, 32};
        CHECK(baseline::place_stamp(dense, first, last, anchor) ==
              sketch::place_stamp(dense, first, last, anchor));
        measure(name, {{"brute", [&] { keep(baseline::place_stamp(dense, first, last, anchor)); }},
                       {"envelope", [&] { keep(sketch::place_stamp(dense, first, last, anchor)); }}});
    };
    stamp("stamp_canvas", {0, 0}, {96, 64});
    stamp("stamp_window", {46, 30}, {50, 34});
}
