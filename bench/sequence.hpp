#pragma once

#include <algorithm>
#include <cstddef>
#include <span>
#include <string_view>
#include <vector>

namespace baseline {

inline std::vector<std::size_t> find_all(std::string_view text, std::string_view pattern) {
    if (pattern.size() > text.size()) return {};
    std::vector<std::size_t> positions;
    for (std::size_t i = 0; i <= text.size() - pattern.size(); ++i) {
        if (text.substr(i, pattern.size()) == pattern) positions.push_back(i);
    }
    return positions;
}

inline std::vector<std::size_t> lis_indices(std::span<const int> values) {
    if (values.empty()) return {};
    std::vector<std::size_t> lengths(values.size(), 1);
    std::vector<std::size_t> parent(values.size(), values.size());
    std::size_t best = 0;
    for (std::size_t i = 0; i < values.size(); ++i) {
        for (std::size_t j = 0; j < i; ++j) {
            if (values[j] < values[i] && lengths[j] + 1 >= lengths[i]) {
                lengths[i] = lengths[j] + 1;
                parent[i] = j;
            }
        }
        if (lengths[i] >= lengths[best]) best = i;
    }

    std::vector<std::size_t> path;
    for (auto i = best; i != values.size(); i = parent[i]) path.push_back(i);
    std::ranges::reverse(path);
    return path;
}

inline std::size_t levenshtein_distance(std::string_view a, std::string_view b) {
    std::vector matrix(a.size() + 1, std::vector<std::size_t>(b.size() + 1));
    for (std::size_t i = 0; i <= a.size(); ++i) matrix[i][0] = i;
    for (std::size_t j = 0; j <= b.size(); ++j) matrix[0][j] = j;
    for (std::size_t i = 1; i <= a.size(); ++i) {
        for (std::size_t j = 1; j <= b.size(); ++j) {
            matrix[i][j] = std::min({matrix[i - 1][j] + 1, matrix[i][j - 1] + 1,
                                     matrix[i - 1][j - 1] + (a[i - 1] != b[j - 1])});
        }
    }
    return matrix.back().back();
}

}
