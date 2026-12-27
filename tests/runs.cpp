#include <sketch/frontier.hpp>
#include "../bench/upload.hpp"
#include "check.hpp"

#include <array>
#include <random>

namespace {

using Rows = std::vector<sketch::DirtyRow>;
using State = sketch::detail::FrontierStart;
using Cost = std::uint64_t;
using Input = std::span<const sketch::DirtyRow>;

std::vector<State> finish(std::span<const sketch::detail::RunStart> pending, int bottom, Cost cost) {
    std::vector<State> result;
    for (auto s : pending) {
        const auto h = static_cast<Cost>(bottom - s.y + 1);
        const auto limit = std::min(s.limit, (cost - s.prefix - 1) / h);
        if (limit < static_cast<Cost>(s.right - s.left)) continue;
        if (!result.empty() && result.back().left == s.left && result.back().right == s.right &&
            result.back().limit >= limit)
            continue;
        result.push_back({s.index, s.prefix, limit, s.left, s.right});
    }
    return result;
}

void check_pending(Input rows, std::span<const Cost> dp,
                   std::span<const sketch::detail::RunStart> pending) {
    std::size_t used = 0;
    Cost previous = 0;
    int width = 0;
    for (std::size_t i = 0; i < rows.size(); ++i) {
        auto left = rows[i].left, right = rows[i].right;
        Cost cap = UINT64_MAX;
        for (auto t = i + 1; t < rows.size(); ++t) {
            left = std::min(left, rows[t].left);
            right = std::max(right, rows[t].right);
            auto gap = static_cast<Cost>(rows[t].y - rows[i].y);
            cap = std::min(cap, (dp[t] - dp[i] - 1) / gap);
        }
        if (right - left != width) previous = 0;
        width = right - left;
        if (cap < static_cast<Cost>(width) || cap <= previous) continue;
        CHECK(used < pending.size());
        auto s = pending[used++];
        CHECK(s.index == i && s.limit == cap && s.prefix == dp[i]);
        CHECK(s.left == left && s.right == right && s.y == rows[i].y);
        previous = cap;
    }
    CHECK(used == pending.size());
}

std::size_t check(Input rows, std::uint32_t fee) {
    const auto expected = baseline::quadratic(rows, fee);
    CHECK(sketch::plan_frontier(rows, fee) == expected);
    std::vector<std::vector<State>> truth;
    auto save = [&](std::size_t, auto live) { truth.emplace_back(live.begin(), live.end()); };
    CHECK(sketch::detail::frontier_plan(rows, fee, save) == expected);

    std::vector<Cost> dp{0};
    for (std::size_t end = 1; end <= rows.size(); ++end)
        dp.push_back(baseline::quadratic(rows.first(end), fee).cost);
    std::size_t peak = 0, next = 0;
    auto inspect = [&](std::size_t last, Cost cost, std::size_t cut, auto pending) {
        CHECK(last >= next && last < rows.size());
        check_pending(rows.first(next + 1), dp, pending);
        CHECK(!pending.empty() && pending.back().index == next);
        const auto prefix = baseline::quadratic(rows.first(last + 1), fee);
        CHECK(cost == prefix.cost && cut == prefix.starts.back());
        for (auto i = next; i <= last; ++i) {
            if (i > next) {
                CHECK(rows[i].y == rows[i - 1].y + 1);
                CHECK(rows[i].left == rows[next].left && rows[i].right == rows[next].right);
            }
            // 在段中停下来，也必须能还原这一行的完整候选表。
            auto materialized = finish(pending, rows[i].y, dp[i + 1]);
            CHECK(materialized.size() == truth[i].size());
            for (std::size_t k = 0; k < materialized.size(); ++k) {
                const auto& a = materialized[k];
                const auto& b = truth[i][k];
                CHECK(a.index == b.index && a.limit == b.limit && a.prefix == b.prefix);
                CHECK(a.left == b.left && a.right == b.right);
            }
        }
        peak = std::max(peak, pending.size());
        if (fee <= 3) CHECK(peak <= 5);
        next = last + 1;
    };
    CHECK(sketch::detail::run_plan(rows, fee, inspect) == expected);
    CHECK(fee == 0 || next == rows.size());
    auto ignore = [](auto, auto, auto, auto) {};
    using Options = sketch::detail::RunOptions;
    next = 0;
    CHECK(sketch::detail::run_plan<Options{.short_record = true, .flat_tie = true}>(
              rows, fee, inspect) == expected);
    CHECK(sketch::detail::run_plan<Options{.group = false}>(rows, fee, ignore) == expected);
    CHECK(sketch::detail::run_plan<Options{.records = false}>(rows, fee, ignore) == expected);
    CHECK(sketch::detail::run_plan<Options{.stack = false}>(rows, fee, ignore) == expected);
    CHECK(sketch::detail::run_plan<Options{.divide = true}>(rows, fee, ignore) == expected);
    return peak;
}

void enumerate(Rows& rows) {
    for (std::uint32_t fee = 0; fee <= 6; ++fee) check(rows, fee);
    if (rows.size() == 5) return;
    const auto first = rows.empty() ? 0 : rows.back().y + 1;
    for (int y = first; y <= first + int(!rows.empty()); ++y)
        for (auto row : {sketch::DirtyRow{y, 0, 1}, {y, 1, 2}, {y, 0, 2}}) {
            rows.push_back(row);
            enumerate(rows);
            rows.pop_back();
        }
}

}

int main() {
    Rows rows;
    enumerate(rows);
    CHECK(check(Rows{{0, 0, 5}, {1, 0, 4}, {2, 0, 3}, {3, 0, 2}, {4, 0, 1}}, 3) == 5);
    CHECK(sketch::plan_frontier(Rows{{0, 0, 1}, {1, 0, 1}, {2, 0, 1}}, 0) ==
          sketch::UploadPlan{3, {0, 1, 2}});
    CHECK(sketch::plan_frontier(Rows{{0, 2, 5}, {2, 2, 5}}, 3) == sketch::UploadPlan{12, {0, 1}});
    const int n = 1'000'000'000;
    for (const auto fee : {0u, 1u, 3u, 4u, UINT32_MAX}) {
        check(Rows{{0, 0, n}, {1, 0, n}, {n - 1, n - 1, n}, {n, 0, n}}, fee);
        check(Rows{{0, 0, 1}, {1, 0, 1}, {2, 0, 1}, {3, 0, 2}, {4, 0, 2}, {5, 0, 2}}, fee);
    }
    std::mt19937 rng(843);
    for (int k = 0; k < 500; ++k) {
        rows.clear();
        int y = 0;
        for (int j = 0; j < 12; ++j) {
            const int left = static_cast<int>(rng() % 18);
            const int right = left + 1 + static_cast<int>(rng() % 10);
            const int length = 1 + static_cast<int>(rng() % 6);
            for (int i = 0; i < length; ++i) rows.push_back({y++, left, right});
            if (rng() % 3 == 0) y += static_cast<int>(rng() % 8);
        }
        check(rows, static_cast<unsigned>(k % 7));
    }
    rows.clear();
    for (int i = 0; i < 20000; ++i) rows.push_back({n - 20000 + i, 0, n});
    CHECK(sketch::plan_frontier(rows, 3) == sketch::detail::frontier_plan(rows, 3, [](auto, auto) {}));
}
