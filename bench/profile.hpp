#pragma once

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <span>
#include <stdexcept>
#include <vector>

namespace baseline {

inline bool fits(std::span<const int> samples, std::size_t i, std::size_t j, int tolerance) {
    const auto dx = static_cast<std::int64_t>(j - i);
    const auto dy = static_cast<std::int64_t>(samples[j]) - samples[i];
    for (auto k = i + 1; k < j; ++k) {
        const auto x = static_cast<std::int64_t>(k - i);
        const auto y = static_cast<std::int64_t>(samples[k]) - samples[i];
        if (std::abs(dx * y - dy * x) > dx * tolerance) return false;
    }
    return true;
}

inline std::vector<std::size_t> simplify(std::span<const int> samples, int tolerance) {
    const auto n = samples.size();
    if (tolerance < 0 || n > 1'000'000'000)
        throw std::invalid_argument("invalid tolerance or profile size");
    if (n == 0) return {};

    std::vector<std::size_t> edges(n, n), parent(n);
    edges[0] = 0;
    for (std::size_t j = 1; j < n; ++j) {
        for (std::size_t i = 0; i < j; ++i) {
            if (edges[i] + 1 >= edges[j]) continue;
            if (fits(samples, i, j, tolerance)) {
                edges[j] = edges[i] + 1;
                parent[j] = i;
                if (i == 0) break;
            }
        }
    }

    std::vector<std::size_t> result;
    for (auto i = n - 1; i != 0; i = parent[i]) result.push_back(i);
    result.push_back(0);
    std::ranges::reverse(result);
    return result;
}

}
