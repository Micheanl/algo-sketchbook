#pragma once

#include <sketch/regular.hpp>

namespace sketch::detail {

inline std::optional<UploadPlan> moving_edges(DirtyInput rows, std::uint32_t fee) {
    if (rows.size() < 2) return std::nullopt;
    const bool forward = rows.front().left < rows.back().left;
    auto left = [=](DirtyRow row) { return forward ? row.left : -row.right; };
    auto right = [=](DirtyRow row) { return forward ? row.right : -row.left; };
    if (static_cast<std::int64_t>(left(rows.back())) - left(rows.front()) < std::ssize(rows) - 1)
        return std::nullopt;
    for (std::size_t j = 1; j < rows.size(); ++j)
        if (left(rows[j]) <= left(rows[j - 1]) || right(rows[j]) < right(rows[j - 1]))
            return std::nullopt;
    std::vector<std::uint64_t> dp(rows.size() + 1);
    std::vector<std::size_t> cuts(rows.size());
    std::size_t first = 0;
    for (std::size_t j = 0; j < rows.size(); ++j) {
        auto best = dp[j] + fee + static_cast<std::uint64_t>(rows[j].right - rows[j].left);
        auto cut = j;
        const int far = right(rows[j]);
        for (auto i = j; i > first;) {
            const auto row = rows[--i];
            const auto area = static_cast<std::uint64_t>(far - left(row)) *
                              static_cast<std::uint64_t>(rows[j].y - row.y + 1);
            if (dp[i] + area >= best) break;
            if (dp[i] + area + fee < best) {
                best = dp[i] + area + fee;
                cut = i;
            }
        }
        first = cut;
        cuts[j] = cut;
        dp[j + 1] = best;
    }
    return reconstruct(dp.back(), cuts);
}

}
