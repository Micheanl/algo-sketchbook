#pragma once

#include <sketch/certificate.hpp>
#include <sketch/monotone.hpp>
#include <sketch/backward.hpp>
#include <sketch/swing.hpp>

namespace sketch::detail {

inline constexpr std::size_t tiny_limit = 24;

inline UploadPlan tiny_plan(DirtyInput rows, std::uint32_t fee) {
    if (rows.size() > tiny_limit) throw std::invalid_argument("short frame expected");
    check_rows(rows);
    std::array<std::uint64_t, tiny_limit + 1> dp;
    std::array<std::size_t, tiny_limit> cut;
    dp[0] = 0;
    for (std::size_t j = 0; j < rows.size(); ++j) {
        auto [y, l, r] = rows[j];
        auto best = dp[j] + fee + static_cast<std::uint64_t>(r - l);
        cut[j] = j;
        for (auto i = j; i > 0;) {
            const auto previous = rows[--i];
            l = std::min(l, previous.left);
            r = std::max(r, previous.right);
            const auto area =
                static_cast<std::uint64_t>(y - previous.y + 1) * static_cast<std::uint64_t>(r - l);
            if (dp[i] + area >= best) break;
            if (dp[i] + area + fee < best) {
                best = dp[i] + area + fee;
                cut[j] = i;
            }
        }
        dp[j + 1] = best;
    }
    UploadPlan result{dp[rows.size()], {}};
    result.starts.reserve(rows.size());
    for (auto i = rows.size(); i; i = cut[i - 1]) result.starts.push_back(cut[i - 1]);
    std::ranges::reverse(result.starts);
    return result;
}

enum class Search { prior, reverse, guarded, direct, grouped };

template <bool tiny = true, bool detect = true, bool moving = false, Search mode = Search::prior>
inline UploadPlan adaptive_plan(DirtyInput rows, std::uint32_t fee) {
    if constexpr (tiny)
        if (rows.size() <= tiny_limit) return tiny_plan(rows, fee);
    if constexpr (!detect) return certified_plan(rows, fee);
    if (!fee) {
        check_rows(rows);
        return separate_rows(rows);
    }
    if constexpr (mode == Search::grouped)
        if (fee <= 12 && early_repeat(rows))
            if (auto plan = backward_runs(rows, fee)) return std::move(*plan);
    if (auto plan = translated(rows, fee)) return std::move(*plan);
    if (fee == 3) {
        if (auto plan = short_plan(rows)) return std::move(*plan);
        const bool repeat = check_rows(rows);
        return repeat ? relative_scan<true>(rows) : relative_scan<false>(rows);
    }
    const bool repeat = check_rows(rows);
    if (certify_separate(rows, fee)) return separate_rows(rows, fee);
    if constexpr (moving) {
        if (!repeat && fee > 3)
            if (auto plan = moving_edges(rows, fee)) return std::move(*plan);
    }
    if constexpr (mode != Search::prior && mode != Search::direct) {
        if (!repeat && fee > 3 && directional_prefix(rows))
            if (auto plan = swing<mode != Search::reverse>(rows, fee)) return std::move(*plan);
    }
    auto solve = [&]<bool group> {
        auto ignore = [](auto, auto, auto, auto) {};
        if (fee < 3)
            return scan_runs<true, RunOptions{.group = group, .short_record = true, .flat_tie = true}>(
                rows, fee, ignore);
        if (fee <= 256)
            return scan_runs<false, RunOptions{.group = group,
                                               .flat_tie = true,
                                               .narrow = true,
                                               .direct = mode == Search::direct}>(rows, fee, ignore);
        return scan_runs<false, RunOptions{.group = group, .flat_tie = true}>(rows, fee, ignore);
    };
    return repeat ? solve.template operator()<true>() : solve.template operator()<false>();
}

}
