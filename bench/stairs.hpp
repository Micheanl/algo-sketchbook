#pragma once

#include <sketch/upload.hpp>

namespace baseline {

inline std::vector<sketch::DirtyRow> alternating_rows(int m, int fee) {
    if (m < 2 || m > 64 || m % 2 || fee < 36 * m * m * m || fee > 100'000'000)
        throw std::invalid_argument("invalid lower bound fixture");
    std::vector<sketch::DirtyRow> rows;
    for (int group = 0; group < m; ++group) {
        const int width = 2 * fee / 3 - group;
        for (int i = 0; i < m; ++i) {
            const int u = i == m - 1 ? 4 * m * m : i + 1;
            const int length = 2 * (width + u) - fee;
            const int left = i % 2 ? fee + width - length : fee;
            rows.push_back({2 * (group * m + i), left, left + length});
        }
    }
    return rows;
}

}
