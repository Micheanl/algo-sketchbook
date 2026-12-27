#pragma once
#include <sketch/regular.hpp>
#include <array>

namespace sketch::detail {

struct RelativeStart {
    int index, left, right;
    std::int8_t saved, room;
};

template <bool group> inline UploadPlan relative_scan(DirtyInput rows) {
    if (rows.size() > 1'000'000'001) throw std::invalid_argument("too many rows");
    const int n = static_cast<int>(rows.size());
    const auto* data = rows.data();
    std::array<RelativeStart, 4> old;
    RelativeStart first{};
    std::vector<int> parent(rows.size());
    std::uint64_t cost = 0;
    int count = 0, prev = 0, extra = 0;
    for (int j = 0; j < n;) {
        const auto [y, l, r] = data[j];
        int end = j + 1;
        if constexpr (group)
            while (end < n && data[end].y == data[end - 1].y + 1 && data[end].left == l &&
                   data[end].right == r)
                ++end;
        const int w = r - l, len = end - j;
        int best = 0, start = j, used = 0, last_width = 0;
        auto accept = [&](int index, int left, int right, std::int64_t credit, bool room) {
            const int width = right - left;
            if (credit <= 0 || width == last_width) return;
            const auto saved = credit - std::int64_t{width - w} * len;
            if (saved <= -3) return;
            if (saved > 0 && saved >= best) {
                best = static_cast<int>(saved);
                start = index;
            }
            RelativeStart state{index, left, right, static_cast<std::int8_t>(saved),
                                static_cast<std::int8_t>(room)};
            if (used == 0)
                first = state;
            else
                old.data()[used] = state;
            ++used;
            last_width = width;
        };
        if (j) {
            const int holes = y - data[j - 1].y - 1;
            if (!holes || (holes <= 2 && w <= 2)) {
                for (int i = 0; i < count; ++i) {
                    const auto s = i == 0 ? first : old.data()[i];
                    const int a = std::min(s.left, l), b = std::max(s.right, r);
                    const int growth = b - a - (s.right - s.left);
                    if (growth > s.room) continue;
                    accept(s.index, a, b, s.saved + extra - 2 * growth - holes * (b - a), false);
                }
                const auto p = data[prev];
                const int a = std::min(p.left, l), b = std::max(p.right, r);
                const int growth = b - a - (p.right - p.left);
                const auto credit =
                    extra - std::int64_t{growth} * (j - prev) - std::int64_t{holes} * (b - a);
                accept(prev, a, b, credit, j - prev == 1 && len == 1 && !holes && credit >= 2);
            }
        }
        count = used;
        prev = j;
        extra = 3 - best;
        cost +=
            static_cast<std::uint64_t>(w) * static_cast<unsigned>(len) + static_cast<unsigned>(extra);
        parent.data()[end - 1] = start;
        j = end;
    }
    UploadPlan out{cost, {}};
    out.starts.reserve(rows.size());
    for (int e = n; e > 0;) {
        e = parent.data()[e - 1];
        out.starts.push_back(static_cast<std::size_t>(e));
    }
    std::ranges::reverse(out.starts);
    return out;
}

inline UploadPlan relative_runs(DirtyInput rows) {
    check_rows(rows);
    return relative_scan<true>(rows);
}
}
