#include "image.hpp"
#include "measure.hpp"
#include "../tests/check.hpp"
#include <random>

void measure_image() {
    std::mt19937 rng(734);
    std::vector<std::uint8_t> data(192 * 128);
    for (auto& x : data) x = static_cast<std::uint8_t>(rng());
    const sketch::GrayImage image{192, 128, data};
    auto blur = [&](auto name, std::size_t r) {
        const auto expected = baseline::box_blur(image, r);
        CHECK(expected == sketch::box_blur(image, r));
        CHECK(expected == baseline::integral_blur(image, r));
        measure(name, {{"direct", [&] { keep(baseline::box_blur(image, r)); }},
                       {"integral", [&] { keep(baseline::integral_blur(image, r)); }},
                       {"columns", [&] { keep(sketch::box_blur(image, r)); }}});
    };
    blur("blur_small", 1);
    blur("blur_wide", 31);
    auto crop = [&](auto name, std::size_t w, std::size_t h) {
        CHECK(sketch::best_crop(image, w, h) == baseline::best_crop(image, w, h));
        measure(name, {{"direct", [&] { keep(baseline::best_crop(image, w, h)); }},
                       {"integral", [&] { keep(sketch::best_crop(image, w, h)); }}});
    };
    crop("crop_icon", 5, 5);
    crop("crop_photo", 80, 60);
}
