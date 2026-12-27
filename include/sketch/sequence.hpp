#pragma once

#include <algorithm>
#include <cstddef>
#include <numeric>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

namespace sketch {

inline std::vector<std::size_t> kmp_find_all(std::string_view text, std::string_view pattern) {
    if (pattern.empty()) {
        std::vector<std::size_t> positions(text.size() + 1);
        std::iota(positions.begin(), positions.end(), std::size_t{0});
        return positions;
    }
    if (pattern.size() > text.size()) return {};

    std::vector<std::size_t> prefix(pattern.size());
    auto advance = [&](std::size_t matched, char c) {
        while (matched && pattern[matched] != c) matched = prefix[matched - 1];
        return matched + (pattern[matched] == c);
    };
    for (std::size_t i = 1; i < pattern.size(); ++i) {
        prefix[i] = advance(prefix[i - 1], pattern[i]);
    }

    std::vector<std::size_t> positions;
    std::size_t matched = 0;
    for (std::size_t i = 0; i < text.size(); ++i) {
        matched = advance(matched, text[i]);
        if (matched == pattern.size()) {
            positions.push_back(i + 1 - matched);
            // 比如在 aaa 里找 aa，刚用过的第二个 a 还能接着用。
            matched = prefix.back();
        }
    }
    return positions;
}

inline std::vector<std::size_t> lis_indices(std::span<const int> values) {
    if (values.empty()) return {};
    std::vector<std::size_t> parent(values.size(), values.size());
    std::vector<std::size_t> tails;
    auto value_at = [&](std::size_t index) { return values[index]; };

    for (std::size_t i = 0; i < values.size(); ++i) {
        auto it = std::ranges::lower_bound(tails, values[i], {}, value_at);
        if (it != tails.begin()) parent[i] = *(it - 1);
        if (it == tails.end()) {
            tails.push_back(i);
        } else {
            *it = i;
        }
    }

    auto index = tails.back();
    for (std::size_t i = tails.size(); i > 0; --i) {
        tails[i - 1] = index;
        index = parent[index];
    }
    return tails;
}

inline std::size_t levenshtein_distance(std::string_view a, std::string_view b) {
    if (a.size() < b.size()) std::swap(a, b);
    if (b.empty()) return a.size();
    std::vector<std::size_t> row(b.size() + 1);
    std::iota(row.begin(), row.end(), std::size_t{0});

    for (char c : a) {
        auto diagonal = row[0]++;
        for (std::size_t j = 1; j <= b.size(); ++j) {
            // 这格马上要被盖掉了，先留给下一格当左上角。
            const auto above = row[j];
            row[j] = std::min({above + 1, row[j - 1] + 1, diagonal + (c != b[j - 1])});
            diagonal = above;
        }
    }
    return row.back();
}

}
