#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <stdexcept>
#include <vector>

namespace sketch {

struct DirtyRow {
    int y, left, right;
};

struct UploadPlan {
    std::uint64_t cost;
    std::vector<std::size_t> starts;
    bool operator==(const UploadPlan&) const = default;
};

namespace detail {

inline bool check_rows(std::span<const DirtyRow> rows) {
    int last = -1, left = -1, right = -1;
    bool repeat = false;
    for (auto [y, l, r] : rows) {
        if (y <= last || y > 1'000'000'000 || l < 0 || l >= r || r > 1'000'000'000)
            throw std::invalid_argument("invalid or unordered dirty row");
        repeat |= (l == left) & (r == right);
        left = l;
        right = r;
        last = y;
    }
    return repeat;
}

inline UploadPlan reconstruct(std::uint64_t cost, std::span<const std::size_t> parent) {
    UploadPlan plan{cost, {}};
    for (auto end = parent.size(); end; end = parent[end - 1]) plan.starts.push_back(parent[end - 1]);
    std::ranges::reverse(plan.starts);
    return plan;
}

template <bool history = true>
inline UploadPlan width_plan(std::span<const DirtyRow> rows, std::uint32_t fee, auto observe) {
    check_rows(rows);
    struct Start {
        std::size_t index;
        std::uint64_t prefix, limit;
        int left, right;
    };
    std::vector<Start> live;
    std::vector<std::size_t> parent(rows.size());
    std::uint64_t prefix = 0;
    for (std::size_t j = 0; j < rows.size(); ++j) {
        const auto [y, l, r] = rows[j];
        auto best = prefix + fee + static_cast<std::uint64_t>(r - l);
        parent[j] = j;
        std::size_t kept = 0;
        for (auto s : live) {
            s.left = std::min(s.left, l);
            s.right = std::max(s.right, r);
            const auto width = static_cast<std::uint64_t>(s.right - s.left);
            const auto gap = static_cast<std::uint64_t>(y - rows[s.index].y);
            // 框只会越来越宽。要是从后面开头一定更省，前面这个起点就可以删了。
            if (width > s.limit || width * gap >= prefix - s.prefix) continue;
            if constexpr (history) s.limit = std::min(s.limit, (prefix - s.prefix - 1) / gap);
            live[kept++] = s;
            const auto cost = s.prefix + fee + width * (gap + 1);
            if (cost < best || (cost == best && s.index > parent[j])) {
                best = cost;
                parent[j] = s.index;
            }
        }
        live.resize(kept);
        live.push_back({j, prefix, 1'000'000'000, l, r});
        observe(j, live.size());
        prefix = best;
    }
    return reconstruct(prefix, parent);
}

}

inline UploadPlan plan_uploads(std::span<const DirtyRow> rows, std::uint32_t fee) {
    return detail::width_plan(rows, fee, [](auto, auto) {});
}

}
