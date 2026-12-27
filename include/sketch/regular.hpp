#pragma once

#include <sketch/runs.hpp>

#include <cstdlib>
#include <optional>

namespace sketch::detail {

using DirtyInput = std::span<const DirtyRow>;

inline std::optional<UploadPlan> translated(DirtyInput rows, std::uint32_t fee) {
    const auto n = rows.size();
    if (n < 2) return std::nullopt;
    const auto dx = std::int64_t{rows[1].left} - rows[0].left;
    const auto dy = std::int64_t{rows[1].y} - rows[0].y;
    const auto dr = std::int64_t{rows[1].right} - rows[0].right;
    if (dx == 0 && dr == 0 && dy == 1) return std::nullopt;
    if (dx != dr && (dy != 1 || n < 3)) return std::nullopt;
    for (std::size_t i = 2; i < n; ++i) {
        const auto& a = rows[i - 1];
        const auto& b = rows[i];
        if (std::int64_t{b.left} - a.left != dx || std::int64_t{b.right} - a.right != dr ||
            std::int64_t{b.y} - a.y != dy)
            return std::nullopt;
    }
    check_rows(rows);
    const auto width = static_cast<std::uint64_t>(rows[0].right - rows[0].left);
    const auto step = static_cast<std::uint64_t>(std::abs(dx));
    const auto gap = static_cast<std::uint64_t>(dy);
    const auto drift = step + static_cast<std::uint64_t>(std::abs(dr));
    const auto last = static_cast<std::uint64_t>(rows.back().right - rows.back().left);
    const auto pixels = dx == dr ? 0 : n * (width + last) / 2;
    auto block = [&](std::uint64_t len) {
        if (dx != dr) return fee + drift * (len - 1) * len / 2;
        return fee + (width + step * (len - 1)) * (1 + gap * (len - 1));
    };
    auto cost = [&](std::size_t groups) {
        const auto q = n / groups, extra = n % groups;
        return (groups - extra) * block(q) + (extra ? extra * block(q + 1) : 0);
    };
    std::size_t lo = 1, hi = n;
    while (lo < hi) {
        const auto mid = lo + (hi - lo) / 2;
        if (cost(mid) < cost(mid + 1))
            hi = mid;
        else
            lo = mid + 1;
    }
    UploadPlan plan{pixels + cost(lo), std::vector<std::size_t>(lo)};
    const auto q = n / lo, extra = n % lo;
    for (std::size_t i = 0; i < lo; ++i) plan.starts[i] = i * q + std::min(i, extra);
    return plan;
}

inline bool certify_separate(DirtyInput rows, std::uint32_t fee) {
    std::uint64_t deficit = 0;
    for (std::size_t j = 1; j < rows.size(); ++j) {
        const auto a = rows[j - 1], b = rows[j];
        const auto span =
            static_cast<std::uint64_t>(std::max(a.right, b.right) - std::min(a.left, b.left));
        const auto area = span * static_cast<std::uint64_t>(b.y - a.y);
        const auto pay = deficit + static_cast<std::uint64_t>(a.right - a.left) + fee;
        deficit = pay > area ? pay - area : 0;
        if (deficit > span - static_cast<std::uint64_t>(b.right - b.left)) return false;
    }
    return true;
}

}
