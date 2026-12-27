#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <stdexcept>
#include <vector>

namespace sketch {

struct GrayImage {
    const std::size_t width, height;
    const std::span<const std::uint8_t> pixels;

    GrayImage(std::size_t w, std::size_t h, std::span<const std::uint8_t> data)
        : width(w), height(h), pixels(data) {
        if (!w || !h || w > std::numeric_limits<std::uint32_t>::max() / h || w * h != data.size())
            throw std::invalid_argument("invalid image dimensions");
    }

    std::uint8_t operator[](std::size_t x, std::size_t y) const { return pixels[y * width + x]; }
};

struct Crop {
    std::size_t x, y;
    std::int64_t score;
    bool operator==(const Crop&) const = default;
};

namespace detail {

class Sums {
    std::size_t stride;
    std::vector<std::int64_t> data;

  public:
    explicit Sums(GrayImage image) : stride(image.width + 1), data(stride * (image.height + 1)) {
        for (std::size_t y = 0; y < image.height; ++y) {
            std::int64_t row = 0;
            for (std::size_t x = 0; x < image.width; ++x) {
                row += image[x, y];
                data[(y + 1) * stride + x + 1] = data[y * stride + x + 1] + row;
            }
        }
    }

    // 左边和上边多留了一排零，贴着边的框也能照常算。
    std::int64_t sum(std::size_t x, std::size_t y, std::size_t right, std::size_t bottom) const {
        return data[bottom * stride + right] - data[bottom * stride + x] - data[y * stride + right] +
               data[y * stride + x];
    }
};

inline void check_crop(GrayImage image, std::size_t w, std::size_t h) {
    if (!w || !h || w > image.width || h > image.height)
        throw std::invalid_argument("crop does not fit");
}

}

inline std::vector<std::uint8_t> box_blur(GrayImage image, std::size_t radius) {
    const auto [w, h, data] = image;
    const auto r = std::min(radius, std::max(w, h));
    std::vector<std::uint8_t> out(data.size());
    // 往下挪一行，只要加上新进来的一行，再减掉刚离开的那行。
    std::vector<std::uint64_t> columns(w);
    auto add = [&](std::size_t y) {
        for (std::size_t x = 0; x < w; ++x) columns[x] += image[x, y];
    };
    for (std::size_t y = 0; y < std::min(r, h); ++y) add(y);
    for (std::size_t y = 0; y < h; ++y) {
        if (y + r < h) add(y + r);
        if (y > r)
            for (std::size_t x = 0; x < w; ++x) columns[x] -= image[x, y - r - 1];
        const auto rows = std::min(y, r) + 1 + std::min(h - y - 1, r);
        std::uint64_t sum = 0;
        for (std::size_t x = 0; x < std::min(w, r); ++x) sum += columns[x];
        for (std::size_t x = 0; x < w; ++x) {
            if (x + r < w) sum += columns[x + r];
            if (x > r) sum -= columns[x - r - 1];
            const auto count = rows * (std::min(x, r) + 1 + std::min(w - x - 1, r));
            out[y * w + x] = static_cast<std::uint8_t>((sum + count / 2) / count);
        }
    }
    return out;
}

inline Crop best_crop(GrayImage image, std::size_t w, std::size_t h, std::uint16_t border_fee = 2) {
    detail::check_crop(image, w, h);
    const detail::Sums sums(image);
    Crop best{0, 0, std::numeric_limits<std::int64_t>::min()};
    for (std::size_t y = 0; y + h <= image.height; ++y) {
        for (std::size_t x = 0; x + w <= image.width; ++x) {
            const auto all = sums.sum(x, y, x + w, y + h);
            // 框太窄就没有中间那块了。四个角各算一次。
            const auto inner = w > 2 && h > 2 ? sums.sum(x + 1, y + 1, x + w - 1, y + h - 1) : 0;
            const auto score = all - border_fee * (all - inner);
            if (score > best.score) best = {x, y, score};
        }
    }
    return best;
}

}
