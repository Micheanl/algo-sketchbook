#pragma once

#include "raster.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

namespace sketch {

using PixelMask = std::span<const std::string>;
inline constexpr auto no_blocker = std::numeric_limits<std::int64_t>::max();

struct Stamp {
    Pixel center;
    std::int64_t clearance2;
    bool operator==(const Stamp&) const = default;
};

namespace detail {

inline Pixel mask_size(PixelMask mask) {
    if (mask.empty() || mask.front().empty() || mask.size() > 500'000'000 / mask.front().size())
        throw std::invalid_argument("invalid mask size");
    for (const auto& row : mask)
        if (row.size() != mask.front().size()) throw std::invalid_argument("ragged mask");
    return {static_cast<int>(mask.front().size()), static_cast<int>(mask.size())};
}

inline void check_window(Pixel size, Pixel first, Pixel last) {
    if (first.x < 0 || first.y < 0 || first.x > last.x || first.y > last.y || last.x > size.x ||
        last.y > size.y)
        throw std::invalid_argument("invalid stamp window");
}

inline std::int64_t square(std::int64_t n) { return n * n; }

inline std::vector<std::int64_t> distance_field(PixelMask mask, Pixel size) {
    const auto [width, height] = size;
    std::vector<std::int64_t> field(static_cast<std::size_t>(width * height), no_blocker);
    auto out = field.begin();
    for (const auto& row : mask) {
        int left = -1, right = width;
        for (int x = 0; x < width; ++x) {
            if (row[static_cast<std::size_t>(x)] == '#') left = x;
            if (left >= 0) out[x] = square(x - left);
        }
        for (int x = width - 1; x >= 0; --x) {
            if (out[x] == 0) right = x;
            if (right < width) out[x] = std::min(out[x], square(right - x));
        }
        out += width;
    }
    if (height == 1) return field;

    struct Site {
        std::int64_t row, cost, first;
    };
    std::vector<Site> envelope;
    for (int x = 0; x < width; ++x) {
        const auto column = field.begin() + x;
        envelope.clear();
        for (int y = 0; y < height; ++y) {
            const auto cost = column[y * width];
            if (cost == no_blocker) continue;
            std::int64_t first = 0;
            while (!envelope.empty()) {
                const auto& prev = envelope.back();
                const auto numerator = cost - prev.cost + square(y) - square(prev.row);
                const auto denominator = 2 * (y - prev.row);
                const auto start = numerator / denominator + (numerator % denominator > 0);
                if (start > prev.first) {
                    first = start;
                    break;
                }
                // 上一行还没轮到当最近点，就已经输给新来的了。
                envelope.pop_back();
            }
            envelope.push_back({y, cost, first});
        }
        if (envelope.empty()) continue;
        std::size_t i = 0;
        for (int y = 0; y < height; ++y) {
            if (i + 1 < envelope.size() && envelope[i + 1].first <= y) ++i;
            const auto& site = envelope[i];
            column[y * width] = site.cost + square(y - site.row);
        }
    }
    return field;
}

}

inline std::vector<std::int64_t> squared_distances(PixelMask mask) {
    return detail::distance_field(mask, detail::mask_size(mask));
}

inline std::optional<Stamp> place_stamp(PixelMask mask, Pixel first, Pixel last, Pixel anchor) {
    const auto size = detail::mask_size(mask);
    detail::check_window(size, first, last);
    if (first.x == last.x || first.y == last.y) return std::nullopt;
    const auto field = detail::distance_field(mask, size);
    std::optional<Stamp> best;
    std::uint64_t nearest = 0;
    for (int y = first.y; y < last.y; ++y) {
        for (int x = first.x; x < last.x; ++x) {
            // 窗口只管落笔点，笔刷可以伸出去，直到碰到画布外的像素。
            const int edge = std::min({x + 1, y + 1, size.x - x, size.y - y});
            const auto index = static_cast<std::size_t>(y * size.x + x);
            const auto clearance = std::min(field[index], detail::square(edge));
            if (clearance == 0 || (best && clearance < best->clearance2)) continue;
            const auto dx = std::int64_t{x} - anchor.x, dy = std::int64_t{y} - anchor.y;
            const auto offset = static_cast<std::uint64_t>(detail::square(dx)) +
                                static_cast<std::uint64_t>(detail::square(dy));
            if (!best || clearance > best->clearance2 || offset < nearest) {
                best = Stamp{{x, y}, clearance};
                nearest = offset;
            }
        }
    }
    return best;
}

}
