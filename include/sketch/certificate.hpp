#pragma once

#include <sketch/relative.hpp>
#include <memory>
#include <numeric>

namespace sketch::detail {
inline std::optional<UploadPlan> short_plan(DirtyInput rows) {
    if (rows.size() < 4) return std::nullopt;
    if (rows.size() > 1'000'000'001) throw std::invalid_argument("too many rows");
    const auto* a = rows.data();
    const int n = static_cast<int>(rows.size());
    auto back = std::make_unique_for_overwrite<unsigned char[]>(rows.size());
    auto* steps = back.get();
    std::uint64_t cost = 0;
    bool any_pairs = false;
    DirtyRow prev{-1, 0, 0};
    int l2 = 0, r2 = 0, l3 = 0, r3 = 0;
    int d1 = 0, d2 = 0, d3 = 0;
    for (int j = 0; j < n; ++j) {
        const auto [y, l, r] = a[j];
        if (y <= prev.y || y > 1'000'000'000 || l < 0 || l >= r || r > 1'000'000'000)
            throw std::invalid_argument("invalid or unordered dirty row");
        const int w = r - l;
        const int a2 = std::min(prev.left, l), b2 = std::max(prev.right, r);
        const int a3 = std::min(l2, l), b3 = std::max(r2, r);
        int delta = w + 3;
        if (j && y - prev.y <= 3) {
            const auto pair_area = std::int64_t{y - prev.y + 1} * (b2 - a2);
            const auto saving = std::int64_t{d1} + w - pair_area;
            if (saving > 0) delta -= static_cast<int>(saving);
            if (j >= 2 && saving > -3) {
                const auto three = std::int64_t{y - a[j - 2].y + 1} * (b3 - a3);
                const auto added = std::int64_t{delta} + d1 + d2;
                if (three + 3 < added) return std::nullopt;
                if (j >= 3) {
                    const auto four =
                        std::int64_t{y - a[j - 3].y + 1} * (std::max(r3, r) - std::min(l3, l));
                    if (four < added + d3) return std::nullopt;
                }
            }
        }
        cost += static_cast<unsigned>(delta);
        const bool pair = delta < w + 3;
        any_pairs |= pair;
        steps[j] = static_cast<unsigned char>(1 + pair);
        d3 = d2;
        d2 = d1;
        d1 = delta;
        prev = a[j];
        l3 = a3;
        r3 = b3;
        l2 = a2;
        r2 = b2;
    }
    if (!any_pairs) {
        UploadPlan out{cost, std::vector<std::size_t>(rows.size())};
        std::iota(out.starts.begin(), out.starts.end(), std::size_t{0});
        return out;
    }
    UploadPlan out{cost, {}};
    out.starts.reserve(rows.size());
    for (int end = n; end > 0;) {
        end -= steps[end - 1];
        out.starts.push_back(static_cast<std::size_t>(end));
    }
    std::ranges::reverse(out.starts);
    return out;
}

inline UploadPlan certified_plan(DirtyInput rows, std::uint32_t fee) {
    if (!fee) {
        check_rows(rows);
        return separate_rows(rows);
    }
    if (auto plan = translated(rows, fee)) return std::move(*plan);
    if (fee == 3) {
        if (auto plan = short_plan(rows)) return std::move(*plan);
        return relative_runs(rows);
    }
    check_rows(rows);
    if (certify_separate(rows, fee)) return separate_rows(rows, fee);
    auto ignore = [](auto, auto, auto, auto) {};
    if (fee < 3)
        return scan_runs<true, RunOptions{.short_record = true, .flat_tie = true}>(rows, fee, ignore);
    if (fee <= 256)
        return scan_runs<false, RunOptions{.flat_tie = true, .narrow = true}>(rows, fee, ignore);
    return scan_runs<false, RunOptions{.flat_tie = true}>(rows, fee, ignore);
}

}
