#pragma once

#include <sketch/image.hpp>

namespace baseline {

inline auto box_blur(sketch::GrayImage image, std::size_t radius) {
    const auto [w, h, data] = image;
    std::vector<std::uint8_t> out(data.size());
    const auto r = std::min(radius, std::max(w, h));
    for (std::size_t y = 0; y < h; ++y)
        for (std::size_t x = 0; x < w; ++x) {
            std::uint64_t sum = 0, count = 0;
            for (auto j = y > r ? y - r : 0; j < h && j <= y + r; ++j)
                for (auto i = x > r ? x - r : 0; i < w && i <= x + r; ++i) {
                    sum += image[i, j];
                    ++count;
                }
            out[y * w + x] = static_cast<std::uint8_t>((sum + count / 2) / count);
        }
    return out;
}

inline std::vector<std::uint8_t> integral_blur(sketch::GrayImage image, std::size_t radius) {
    const auto [w, h, data] = image;
    const sketch::detail::Sums sums(image);
    std::vector<std::uint8_t> out(data.size());
    const auto r = std::min(radius, std::max(w, h));
    for (std::size_t y = 0; y < h; ++y) {
        const auto top = y - std::min(y, r), bottom = std::min(h, y + r + 1);
        for (std::size_t x = 0; x < w; ++x) {
            const auto left = x - std::min(x, r), right = std::min(w, x + r + 1);
            const auto count = static_cast<std::int64_t>((right - left) * (bottom - top));
            out[y * w + x] =
                static_cast<std::uint8_t>((sums.sum(left, top, right, bottom) + count / 2) / count);
        }
    }
    return out;
}

inline sketch::Crop best_crop(sketch::GrayImage image, std::size_t w, std::size_t h,
                              std::uint16_t border_fee = 2) {
    sketch::detail::check_crop(image, w, h);
    sketch::Crop best{0, 0, std::numeric_limits<std::int64_t>::min()};
    for (std::size_t y = 0; y <= image.height - h; ++y) {
        for (std::size_t x = 0; x <= image.width - w; ++x) {
            std::int64_t score = 0;
            for (std::size_t j = 0; j < h; ++j)
                for (std::size_t i = 0; i < w; ++i) {
                    const bool edge = !i || !j || i + 1 == w || j + 1 == h;
                    score += image[x + i, y + j] * (edge ? 1 - border_fee : 1);
                }
            if (score > best.score) best = {x, y, score};
        }
    }
    return best;
}

}
