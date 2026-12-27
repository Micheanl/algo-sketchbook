#include "measure.hpp"
#include "ridge.hpp"
#include "../tests/check.hpp"

#include <random>

void measure_ridge() {
    std::mt19937 rng(143);
    std::vector<std::uint8_t> pixels(320 * 192);
    for (auto& v : pixels) v = static_cast<std::uint8_t>(rng());
    const sketch::GrayImage image(320, 192, pixels);
    auto run = [&](std::string_view name, std::size_t radius, std::uint16_t fee) {
        CHECK(baseline::bright_ridge(image, radius, fee) == sketch::bright_ridge(image, radius, fee));
        measure(name, {{"scan", [&] { keep(baseline::bright_ridge(image, radius, fee)); }},
                       {"queues", [&] { keep(sketch::bright_ridge(image, radius, fee)); }}});
    };
    run("ridge_local", 2, 5);
    run("ridge_wide", 96, 5);
    std::ranges::fill(pixels, 128);
    run("ridge_flat", 24, 0);
}
