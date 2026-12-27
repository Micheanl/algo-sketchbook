#pragma once

#include <sketch/regular.hpp>

#include <memory>

namespace sketch::detail {

inline bool directional_prefix(DirtyInput rows) {
    constexpr auto samples = 16u;
    if (rows.size() < samples || std::size_t(rows.back().y - rows.front().y) + 1 != rows.size())
        return false;
    auto width = [](DirtyRow row) { return row.right - row.left; };
    const auto a = rows.front(), b = rows[samples - 1];
    const bool left = a.left < b.left, right = a.right < b.right, wide = width(a) < width(b);
    bool l = true, r = true, w = true;
    for (unsigned i = 1; i < samples; ++i) {
        auto prev = rows[i - 1], cur = rows[i];
        l &= left ? prev.left < cur.left : prev.left > cur.left;
        r &= right ? prev.right < cur.right : prev.right > cur.right;
        w &= wide ? width(prev) < width(cur) : width(prev) > width(cur);
        if (!(l || r || w)) return false;
    }
    return true;
}

template <bool certify = true>
inline std::optional<UploadPlan> swing(DirtyInput rows, std::uint32_t fee) {
    using Cost = std::uint64_t;
    if (rows.empty() || std::size_t(rows.back().y - rows.front().y) + 1 != rows.size())
        return std::nullopt;
    struct Node {
        Cost prefix;
        int left, right;
    };
    auto nodes = std::make_unique_for_overwrite<Node[]>(rows.size());
    auto cuts = std::make_unique_for_overwrite<unsigned[]>(rows.size());
    int gl = rows.front().left, gr = rows.front().right, wl = gl, wr = gr;
    unsigned last = 0, first = 0;
    Cost prefix = 0;
    auto budget = static_cast<std::int64_t>(rows.size()) * 48;
    for (unsigned j = 0; j < rows.size(); ++j) {
        auto [y, l, r] = rows[j];
        nodes[j] = {prefix, l, r};
        auto best = prefix + static_cast<Cost>(r - l);
        auto cut = j;
        const bool stable = certify && (l >= wl || gl == wl) && (r <= wr || gr == wr);
        wl = l;
        wr = r;
        const auto stop = stable ? last : first;
        const Cost margin = !certify || stable ? fee : Cost{fee} * 2;
        auto i = j;
        while (i > stop) {
            const auto prev = nodes[--i];
            l = std::min(l, prev.left);
            r = std::max(r, prev.right);
            const auto candidate = prev.prefix + (j - i + 1) * static_cast<Cost>(r - l);
            if (candidate >= best + margin) break;
            if (candidate < best) {
                wl = l;
                wr = r;
                best = candidate;
                cut = i;
            }
        }
        budget -= j - i;
        if (budget < 0) return std::nullopt;
        last = cut;
        if constexpr (!certify) {
            first = 0;
        } else if (stable) {
            gl = std::min(gl, l);
            gr = std::max(gr, r);
        } else {
            gl = l;
            gr = r;
            first = i;
        }
        prefix = best + fee;
        cuts[j] = cut;
    }
    UploadPlan out{prefix, {}};
    for (auto i = rows.size(); i;) {
        i = cuts[i - 1];
        out.starts.push_back(i);
    }
    std::ranges::reverse(out.starts);
    return out;
}
}
