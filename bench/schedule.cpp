#include "trace.hpp"
#include "upload.hpp"
#include "measure.hpp"
#include "../tests/check.hpp"
#include <sketch/runs.hpp>

namespace {
using namespace sketch;

// 这组只改变计算下一刀的时机。两边都按单行处理，保留相同的存储和回溯方式。
template <bool immediate> UploadPlan solve(std::span<const DirtyRow> rows, std::uint32_t fee) {
    detail::check_rows(rows);
    using Cost = std::uint64_t;
    using State = detail::RunStart;
    std::vector<State> live;
    std::vector<std::size_t> parent(rows.size());
    Cost prefix = 0;
    auto filter = [&](Cost price, int y, auto visit) {
        std::size_t kept = 0;
        Cost last_width = 0, last_limit = 0;
        for (auto s : live) {
            const auto width = static_cast<Cost>(s.right - s.left);
            const auto distance = static_cast<Cost>(y - s.y);
            if (width > s.limit || s.prefix + width * distance >= price) continue;
            s.limit = std::min(s.limit, (price - s.prefix - 1) / distance);
            if (width == last_width && s.limit <= last_limit) continue;
            last_width = width;
            last_limit = s.limit;
            live[kept++] = s;
            visit(s);
        }
        live.resize(kept);
    };
    for (std::uint32_t j = 0; j < rows.size(); ++j) {
        const auto [y, l, r] = rows[j];
        auto best = prefix + fee + static_cast<Cost>(r - l);
        parent[j] = j;
        for (auto& s : live) {
            s.left = std::min(l, s.left);
            s.right = std::max(r, s.right);
        }
        auto score = [&](const State& s) {
            const auto cost =
                s.prefix + fee + static_cast<Cost>(s.right - s.left) * static_cast<Cost>(y - s.y + 1);
            if (cost < best || (cost == best && s.index > parent[j])) {
                parent[j] = s.index;
                best = cost;
            }
        };
        if (immediate && j > 0 && y == rows[j - 1].y + 1) {
            for (const auto& s : live) score(s);
        } else
            filter(prefix, y, score);
        live.push_back({prefix, UINT64_MAX, j, y, l, r});
        if constexpr (immediate) filter(best, y + 1, [](const State&) {});
        prefix = best;
    }
    return detail::reconstruct(prefix, parent);
}
}

int main(int argc, char** argv) {
    header();
    for (int i = 1; i < argc; ++i) {
        const std::filesystem::path path = argv[i];
        const auto frames = replay::read_frames(path);
        for (const auto& rows : frames) {
            const auto full = baseline::quadratic(rows, 3);
            CHECK(full == solve<true>(rows, 3));
            CHECK(full == solve<false>(rows, 3));
        }
        auto batch = [&](auto method) {
            for (const auto& rows : frames) keep(method(rows, 3));
        };
        measure(path.stem().string(), {{"immediate", [&] { batch(solve<true>); }},
                                       {"deferred", [&] { batch(solve<false>); }}});
    }
}
