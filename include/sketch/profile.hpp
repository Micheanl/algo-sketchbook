#pragma once

#include <algorithm>
#include <cstdint>
#include <span>
#include <stdexcept>
#include <vector>

namespace sketch {

inline std::vector<std::size_t> simplify(std::span<const int> samples, int tolerance) {
    if (tolerance < 0 || samples.size() > 1'000'000'000)
        throw std::invalid_argument("invalid tolerance or profile size");
    if (samples.empty()) return {};

    struct Slope {
        std::int64_t rise, run;

        bool operator<(const Slope& rhs) const { return rise * rhs.run < rhs.rise * run; }
    };

    const auto n = samples.size();
    std::vector<std::size_t> edges(n, n), parent(n);
    edges[0] = 0;
    for (std::size_t i = 0; i + 1 < n; ++i) {
        if (edges[i] + 1 >= edges.back()) continue;
        Slope low{}, high{};
        for (auto j = i + 1; j < n; ++j) {
            const auto dx = static_cast<std::int64_t>(j - i);
            const auto dy = static_cast<std::int64_t>(samples[j]) - samples[i];
            const Slope slope{dy, dx};
            if (j == i + 1 || (!(slope < low) && !(high < slope))) {
                if (edges[i] + 1 < edges[j]) {
                    edges[j] = edges[i] + 1;
                    parent[j] = i;
                }
            }
            // 这一步没接上，后面的点还有可能接上。等斜率范围彻底空了再停。
            const Slope left{dy - tolerance, dx}, right{dy + tolerance, dx};
            low = j == i + 1 ? left : std::max(low, left);
            high = j == i + 1 ? right : std::min(high, right);
            if (high < low) break;
        }
    }

    std::vector<std::size_t> result;
    for (auto i = n - 1; i != 0; i = parent[i]) result.push_back(i);
    result.push_back(0);
    std::ranges::reverse(result);
    return result;
}

}
