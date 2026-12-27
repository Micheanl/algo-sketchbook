#include <sketch/ridge.hpp>

#include "../bench/ridge.hpp"
#include "check.hpp"

#include <array>
#include <random>

using namespace sketch;

Ridge enumerate(GrayImage image, std::size_t radius, std::uint16_t fee) {
    std::vector<std::size_t> path(image.height);
    Ridge best{-1, {}};
    auto visit = [&](this auto&& self, std::size_t count) -> void {
        if (count) {
            for (std::size_t x = 0; x < image.width; ++x) {
                path[count - 1] = x;
                self(count - 1);
            }
            return;
        }
        std::int64_t score = image[path[0], 0];
        for (std::size_t y = 1; y < image.height; ++y) {
            const auto [low, high] = std::minmax(path[y - 1], path[y]);
            if (high - low > radius) return;
            score += image[path[y], y] - fee * static_cast<std::int64_t>(high - low);
        }
        if (score > best.score) best = {score, path};
    };
    visit(image.height);
    return best;
}

void examples() {
    const std::uint8_t ramp[]{9, 5, 0, 0, 1, 9, 0, 1, 9};
    CHECK(bright_ridge({3, 3, ramp}, 0, 1) == Ridge{18, {2, 2, 2}});
    CHECK(bright_ridge({3, 3, ramp}, 1, 1) == Ridge{22, {1, 2, 2}});
    CHECK(bright_ridge({3, 3, ramp}, SIZE_MAX, 1) == Ridge{25, {0, 2, 2}});
    const std::uint8_t tied_right[]{0, 4, 6, 10, 0, 0};
    CHECK(bright_ridge({3, 2, tied_right}, 2, 2) == Ridge{12, {1, 0}});
    const std::uint8_t tied_left[]{6, 4, 0, 0, 0, 10};
    CHECK(bright_ridge({3, 2, tied_left}, 2, 2) == Ridge{12, {0, 2}});
    const std::uint8_t split[]{6, 0, 6, 0, 10, 0};
    CHECK(bright_ridge({3, 2, split}, 1, 2) == Ridge{14, {0, 1}});
    const std::uint8_t strip[]{5, 9, 9, 5};
    CHECK(bright_ridge({4, 1, strip}, 1, 0) == Ridge{9, {1}});
    CHECK(bright_ridge({1, 4, strip}, SIZE_MAX, UINT16_MAX) == Ridge{28, {0, 0, 0, 0}});
    constexpr std::size_t w = 70'001;
    std::vector<std::uint8_t> wide(2 * w);
    wide[w - 1] = wide.back() = 255;
    CHECK(bright_ridge({w, 2, wide}, SIZE_MAX, UINT16_MAX) == Ridge{510, {w - 1, w - 1}});
}

int main() {
    examples();
    for (unsigned mask = 0; mask < 512; ++mask) {
        std::array<std::uint8_t, 9> pixels{};
        for (unsigned i = 0; i < 9; ++i) pixels[i] = (mask & (1u << i)) ? 2 : 0;
        const GrayImage image(3, 3, pixels);
        for (auto r : std::array<std::size_t, 4>{0, 1, 2, SIZE_MAX}) {
            for (auto fee : std::array<std::uint16_t, 4>{0, 1, 2, UINT16_MAX}) {
                const auto expected = enumerate(image, r, fee);
                CHECK(baseline::bright_ridge(image, r, fee) == expected);
                CHECK(bright_ridge(image, r, fee) == expected);
            }
        }
    }
    std::mt19937 rng(129);
    for (int run = 0; run < 500; ++run) {
        const auto w = rng() % 48 + 1, h = rng() % 24 + 1;
        std::vector<std::uint8_t> pixels(w * h);
        for (auto& p : pixels) p = static_cast<std::uint8_t>(rng());
        const GrayImage image(w, h, pixels);
        const auto r = rng() % (w + 10);
        const auto fee = static_cast<std::uint16_t>(rng() % 64);
        CHECK(bright_ridge(image, r, fee) == baseline::bright_ridge(image, r, fee));
    }
}
