#pragma once

#include "upload.hpp"

#include <array>
#include <numeric>
#include <type_traits>

namespace sketch::detail {

struct RunStart {
    std::uint64_t prefix, limit;
    std::uint32_t index;
    int y, left, right;
};

inline UploadPlan separate_rows(std::span<const DirtyRow> rows) {
    UploadPlan plan{0, std::vector<std::size_t>(rows.size())};
    std::iota(plan.starts.begin(), plan.starts.end(), std::size_t{0});
    for (const auto row : rows) plan.cost += static_cast<std::uint64_t>(row.right - row.left);
    return plan;
}

struct RunOptions {
    bool group = true;
    bool records = true;
    bool stack = true;
    bool divide = false;
};

template <bool small, RunOptions options>
inline UploadPlan scan_runs(std::span<const DirtyRow> rows, std::uint32_t fee, auto observe) {
    using Cost = std::uint64_t;
    // 四个旧起点，再给刚读到的这一段留个位置。单侧对照组最多需要七个。
    std::conditional_t<small, std::array<RunStart, options.records ? 5 : 7>, std::vector<RunStart>>
        live;
    std::vector<std::uint32_t> parent(rows.size());
    std::size_t count = 0;
    Cost prefix = 0;
    for (std::uint32_t a = 0; a < rows.size();) {
        const auto [y, l, r] = rows[a];
        auto end = a + 1;
        if constexpr (options.group) {
            // 中间隔了空行就不能连起来，哪怕两边一样宽。
            while (end < rows.size() && rows[end].y == rows[end - 1].y + 1 && rows[end].left == l &&
                   rows[end].right == r)
                ++end;
        }

        const auto length = end - a;
        auto best = prefix + static_cast<Cost>(r - l) * length;
        auto cut = a;
        std::size_t kept = 0;
        Cost last_width = 0, last_limit = 0;
        for (std::size_t i = 0; i < count; ++i) {
            auto s = live[i];
            s.left = std::min(s.left, l);
            s.right = std::max(s.right, r);
            const auto width = static_cast<Cost>(s.right - s.left);
            if (width > s.limit) continue;
            const auto gap = static_cast<Cost>(y - s.y);
            const auto above = s.prefix + width * gap;
            if (above >= prefix) continue;

            // 到了真正的下一行再算上限，上一段结尾就不用回头扫一遍。
            if constexpr (small && !options.divide) {
                // 整段重开最多多付三个像素。隔了三行，允许的宽度就多不出一列。
                if (gap >= 3)
                    s.limit = width;
                else
                    s.limit = std::min(s.limit, (prefix - s.prefix - 1) >> (gap - 1));
            } else {
                s.limit = std::min(s.limit, (prefix - s.prefix - 1) / gap);
            }
            if constexpr (options.records) {
                if (width == last_width && s.limit <= last_limit) continue;
                last_width = width;
                last_limit = s.limit;
            }
            live[kept++] = s;
            const auto cost = above + width * length;
            if (cost < best || (cost == best && s.index > cut)) {
                best = cost;
                cut = s.index;
            }
        }
        if constexpr (!small) {
            if (kept == live.size()) live.emplace_back();
        }
        live[kept++] = {prefix, std::numeric_limits<Cost>::max(), a, y, l, r};
        count = kept;
        parent[end - 1] = cut;
        prefix = best + fee;
        observe(end - 1, prefix, cut, std::span<const RunStart>(live.data(), count));
        a = end;
    }
    UploadPlan plan{prefix, {}};
    for (auto end = rows.size(); end; end = parent[end - 1]) plan.starts.push_back(parent[end - 1]);
    std::ranges::reverse(plan.starts);
    return plan;
}

template <RunOptions options = RunOptions{}>
inline UploadPlan run_plan(std::span<const DirtyRow> rows, std::uint32_t fee, auto observe) {
    check_rows(rows);
    if (!fee) return separate_rows(rows);
    if constexpr (options.stack) {
        if (fee <= 3) return scan_runs<true, options>(rows, fee, observe);
    }
    return scan_runs<false, options>(rows, fee, observe);
}

}
