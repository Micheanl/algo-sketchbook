#pragma once

#include <sketch/regular.hpp>
#include <memory>

namespace sketch::detail {

inline bool early_repeat(DirtyInput rows) {
    for (std::size_t i = 1; i < std::min<std::size_t>(rows.size(), 16); ++i)
        if (rows[i].left == rows[i - 1].left && rows[i].right == rows[i - 1].right) return true;
    return false;
}

inline std::optional<UploadPlan> backward_runs(DirtyInput rows, std::uint32_t fee) {
    if (!fee) return std::nullopt;
    if (rows.size() > 1'000'000'001) throw std::invalid_argument("too many rows");
    using Cost = std::uint64_t;
    struct Head {
        Cost prefix;
        int y, left, right;
        unsigned index;
    };
    auto heads = std::make_unique_for_overwrite<Head[]>(rows.size());
    auto cuts = std::make_unique_for_overwrite<unsigned[]>(rows.size());
    Cost cost = 0;
    unsigned count = 0;
    int bottom = 0;
    std::int64_t budget = 128;
    for (unsigned start = 0; start < rows.size();) {
        auto [y, l, r] = rows[start];
        if (y < bottom || y > 1'000'000'000 || l < 0 || l >= r || r > 1'000'000'000)
            throw std::invalid_argument("invalid or unordered dirty row");
        auto end = start + 1;
        while (end < rows.size() && rows[end].left == l && rows[end].right == r &&
               rows[end].y == rows[end - 1].y + 1) {
            if (rows[end].y > 1'000'000'000) throw std::invalid_argument("invalid row");
            ++end;
        }
        bottom = rows[end - 1].y + 1;
        heads[count] = {cost, y, l, r, start};
        auto best = cost + static_cast<Cost>(r - l) * (end - start);
        auto cut = count;
        auto i = count;
        while (i) {
            const auto prev = heads[--i];
            l = std::min(l, prev.left);
            r = std::max(r, prev.right);
            const auto price =
                prev.prefix + static_cast<Cost>(r - l) * static_cast<Cost>(bottom - prev.y);
            if (price < best) {
                best = price;
                cut = i;
            } else if (price >= best + fee)
                break;
        }
        budget += 8;
        budget -= count - i;
        if (budget < 0) return std::nullopt;
        cuts[count++] = cut;
        cost = best + fee;
        start = end;
    }
    UploadPlan result{cost, {}};
    result.starts.reserve(count);
    for (auto k = count; k;) {
        k = cuts[k - 1];
        result.starts.push_back(heads[k].index);
    }
    std::ranges::reverse(result.starts);
    return result;
}

}
