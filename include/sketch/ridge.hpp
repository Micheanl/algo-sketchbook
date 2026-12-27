#pragma once

#include "image.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace sketch {

struct Ridge {
    std::int64_t score;
    std::vector<std::size_t> columns;
    bool operator==(const Ridge&) const = default;
};

inline Ridge bright_ridge(GrayImage image, std::size_t radius, std::uint16_t move_fee) {
    const auto [w, h, pixels] = image;
    radius = std::min(radius, w - 1);
    std::vector<std::int64_t> prev(w), row(w);
    for (std::size_t x = 0; x < w; ++x) prev[x] = pixels[x];
    std::vector<std::uint32_t> parent((h - 1) * w);
    struct Candidate {
        std::size_t step;
        std::int64_t value;
    };
    std::vector<Candidate> queue(w);

    for (std::size_t y = 1; y < h; ++y) {
        auto sweep = [&](bool reverse) {
            auto column = [&](std::size_t i) { return reverse ? w - 1 - i : i; };
            std::size_t head = 0, tail = 0;
            for (std::size_t i = 0; i < w; ++i) {
                const auto x = column(i);
                const auto shift = static_cast<std::int64_t>(i) * move_fee;
                const auto value = prev[x] + shift;
                if (head < tail && i - queue[head].step > radius) ++head;
                // 同分选靠左的列，从右往左扫时就得留新来的那个。
                while (head < tail &&
                       (reverse ? queue[tail - 1].value <= value : queue[tail - 1].value < value))
                    --tail;
                queue[tail++] = {i, value};
                const auto score = queue[head].value - shift + image[x, y];
                if (!reverse || score > row[x]) {
                    row[x] = score;
                    parent[(y - 1) * w + x] = static_cast<std::uint32_t>(column(queue[head].step));
                }
            }
        };
        sweep(false);
        sweep(true);
        prev.swap(row);
    }

    const auto best = std::ranges::max_element(prev);
    Ridge result{*best, std::vector<std::size_t>(h)};
    result.columns.back() = static_cast<std::size_t>(best - prev.begin());
    for (auto y = h - 1; y > 0; --y) result.columns[y - 1] = parent[(y - 1) * w + result.columns[y]];
    return result;
}

}
