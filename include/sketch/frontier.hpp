#pragma once

#include <sketch/adaptive.hpp>

namespace sketch::detail {

struct FrontierStart {
    std::size_t index;
    std::uint64_t prefix, limit;
    int left, right;
};

template <bool merge_equal = true, class List = std::vector<FrontierStart>, bool bounded = false>
inline UploadPlan frontier_plan(std::span<const DirtyRow> rows, std::uint32_t fee, auto observe) {
    check_rows(rows);
    if constexpr (bounded) {
        if (fee > 3) throw std::invalid_argument("small fee expected");
    }
    List live;
    [[maybe_unused]] auto cap = [](std::uint64_t amount, std::uint64_t height, std::uint64_t width) {
        if (height < 3) return (amount - 1) >> (height - 1);
        return width * height < amount ? width : width - 1;
    };
    std::vector<std::size_t> parent(rows.size());
    std::uint64_t prefix = 0;
    for (std::size_t j = 0; j < rows.size(); ++j) {
        const auto [y, l, r] = rows[j];
        auto best = prefix + fee + static_cast<std::uint64_t>(r - l);
        parent[j] = j;
        for (auto& s : live) {
            s.left = std::min(s.left, l);
            s.right = std::max(s.right, r);
            const auto gap = static_cast<std::uint64_t>(y - rows[s.index].y);
            // 上次只知道下一行最早在哪儿。现在有了实际行号，空行也得算上。
            if (y != rows[j - 1].y + 1) {
                if constexpr (bounded)
                    s.limit = std::min(s.limit, cap(prefix - s.prefix, gap,
                                                    static_cast<std::uint64_t>(s.right - s.left)));
                else
                    s.limit = std::min(s.limit, (prefix - s.prefix - 1) / gap);
            }
            const auto cost = s.prefix + fee + static_cast<std::uint64_t>(s.right - s.left) * (gap + 1);
            if (cost < best || (cost == best && s.index > parent[j])) {
                best = cost;
                parent[j] = s.index;
            }
        }

        live.push_back({j, prefix, std::numeric_limits<std::uint64_t>::max(), l, r});
        std::size_t kept = 0;
        for (auto s : live) {
            const auto height = static_cast<std::uint64_t>(y - rows[s.index].y + 1);
            const auto width = static_cast<std::uint64_t>(s.right - s.left);
            // 这一行已经算完了。接下来可以跟从下一行重新开框的方案比。
            if constexpr (bounded)
                s.limit = std::min(s.limit, cap(best - s.prefix, height, width));
            else
                s.limit = std::min(s.limit, (best - s.prefix - 1) / height);
            if (s.limit < width) continue;
            if constexpr (merge_equal) {
                if (kept) {
                    const auto& earlier = live[kept - 1];
                    if (earlier.left == s.left && earlier.right == s.right && earlier.limit >= s.limit)
                        continue;
                }
            }
            live[kept++] = s;
        }
        live.resize(kept);
        observe(j, std::span<const FrontierStart>(live));
        prefix = best;
    }
    return reconstruct(prefix, parent);
}

}

namespace sketch {

inline UploadPlan plan_frontier(std::span<const DirtyRow> rows, std::uint32_t fee) {
    return detail::adaptive_plan<true, true, true, detail::Search::grouped>(rows, fee);
}

}
