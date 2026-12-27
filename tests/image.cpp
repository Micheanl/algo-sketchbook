#include <sketch/image.hpp>
#include "../bench/image.hpp"
#include "check.hpp"
#include <array>
#include <random>

using namespace sketch;

void compare(GrayImage image) {
    for (auto r : std::array<std::size_t, 5>{0, 1, 2, 4, SIZE_MAX}) {
        const auto expected = baseline::box_blur(image, r);
        CHECK(box_blur(image, r) == expected);
        CHECK(baseline::integral_blur(image, r) == expected);
    }
    for (std::size_t h = 1; h <= image.height; ++h)
        for (std::size_t w = 1; w <= image.width; ++w)
            for (std::uint16_t fee : std::array<std::uint16_t, 4>{0, 1, 2, UINT16_MAX})
                CHECK(best_crop(image, w, h, fee) == baseline::best_crop(image, w, h, fee));
}

int main() {
    const std::uint8_t pair[]{0, 255};
    CHECK(box_blur({1, 2, pair}, 1) == std::vector<std::uint8_t>{128, 128});
    CHECK(best_crop({2, 1, pair}, 1, 1) == Crop{0, 0, 0});
    const std::uint8_t spot[]{0, 0, 0, 0, 0, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0};
    CHECK(best_crop({5, 3, spot}, 3, 3, 0) == Crop{0, 0, 10});
    CHECK(best_crop({5, 3, spot}, 3, 3, 2) == Crop{1, 0, 10});
    for (unsigned mask = 0; mask < 512; ++mask) {
        std::array<std::uint8_t, 9> pixels{};
        for (unsigned i = 0; i < 9; ++i) pixels[i] = (mask & (1u << i)) ? 255 : 0;
        compare({3, 3, pixels});
    }
    std::mt19937 rng(114);
    for (std::size_t h = 1; h <= 8; ++h)
        for (std::size_t w = 1; w <= 9; ++w) {
            std::vector<std::uint8_t> data(w * h);
            for (auto& v : data) v = static_cast<std::uint8_t>(rng());
            compare({w, h, data});
        }

    auto invalid = [](auto action) {
        try {
            action();
            CHECK(false);
        } catch (const std::invalid_argument&) {
        }
    };
    invalid([&] { GrayImage{0, 1, pair}; });
    invalid([&] { GrayImage{1, 2, {}}; });
    invalid([&] { GrayImage{SIZE_MAX, 2, pair}; });
    invalid([&] { best_crop({2, 1, pair}, 0, 1); });
    invalid([&] { best_crop({2, 1, pair}, 2, 2); });
}
