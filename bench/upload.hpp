#pragma once

#include <sketch/upload.hpp>

namespace baseline {

inline sketch::UploadPlan quadratic(std::span<const sketch::DirtyRow> rows, std::uint32_t fee) {
    sketch::detail::check_rows(rows);
    std::vector<std::uint64_t> dp(rows.size() + 1);
    std::vector<std::size_t> parent(rows.size());
    for (std::size_t j = 0; j < rows.size(); ++j) {
        auto [y, l, r] = rows[j];
        dp[j + 1] = std::numeric_limits<std::uint64_t>::max();
        for (auto end = j + 1; end > 0; --end) {
            const auto i = end - 1;
            l = std::min(l, rows[i].left);
            r = std::max(r, rows[i].right);
            const auto area =
                static_cast<std::uint64_t>(r - l) * static_cast<std::uint64_t>(y - rows[i].y + 1);
            const auto value = dp[i] + area + fee;
            if (value < dp[j + 1]) {
                parent[j] = i;
                dp[j + 1] = value;
            }
        }
    }
    return sketch::detail::reconstruct(dp.back(), parent);
}

template <bool include_gap = false>
inline sketch::UploadPlan pelt_plan(std::span<const sketch::DirtyRow> rows, std::uint32_t fee,
                                    auto observe) {
    sketch::detail::check_rows(rows);
    struct Choice {
        std::size_t index;
        std::uint64_t prefix;
        int left, right;
    };
    std::vector<Choice> live;
    std::vector<std::size_t> parent(rows.size());
    std::uint64_t prefix = 0;
    for (std::size_t j = 0; j < rows.size(); ++j) {
        const auto [y, l, r] = rows[j];
        auto best = prefix + fee + static_cast<std::uint64_t>(r - l);
        parent[j] = j;
        std::size_t kept = 0;
        for (auto s : live) {
            const auto top = rows[s.index].y;
            const auto h = static_cast<std::uint64_t>((include_gap ? y : rows[j - 1].y + 1) - top);
            if (s.prefix + h * static_cast<std::uint64_t>(s.right - s.left) >= prefix) continue;
            s.left = std::min(s.left, l);
            s.right = std::max(s.right, r);
            const auto cost =
                s.prefix + fee +
                static_cast<std::uint64_t>(y - top + 1) * static_cast<std::uint64_t>(s.right - s.left);
            if (cost < best || (cost == best && s.index > parent[j])) {
                best = cost;
                parent[j] = s.index;
            }
            live[kept++] = s;
        }
        live.resize(kept);
        live.push_back({j, prefix, l, r});
        observe(j, live.size());
        prefix = best;
    }
    return sketch::detail::reconstruct(prefix, parent);
}

inline auto pelt(std::span<const sketch::DirtyRow> rows, std::uint32_t fee) {
    return pelt_plan(rows, fee, [](auto, auto) {});
}

inline auto gap_aware(std::span<const sketch::DirtyRow> rows, std::uint32_t fee) {
    return pelt_plan<true>(rows, fee, [](auto, auto) {});
}

inline auto latest(std::span<const sketch::DirtyRow> rows, std::uint32_t fee) {
    return sketch::detail::width_plan<false>(rows, fee, [](auto, auto) {});
}

}
