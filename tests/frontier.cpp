#include <sketch/frontier.hpp>
#include "../bench/upload.hpp"
#include "../bench/stairs.hpp"
#include "check.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <random>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace {

using sketch::DirtyRow;
using Rows = std::vector<DirtyRow>;
using States = std::vector<std::pair<std::size_t, std::uint64_t>>;

States reference(std::span<const DirtyRow> rows, std::span<const std::uint64_t> dp, bool merge) {
    std::vector<int> widths;
    std::vector<std::uint64_t> limits;
    States result;
    for (std::size_t s = 0; s < rows.size(); ++s) {
        auto [y, left, right] = rows[s];
        for (auto row : rows.subspan(s)) {
            left = std::min(left, row.left);
            right = std::max(right, row.right);
        }
        auto limit = std::numeric_limits<std::uint64_t>::max();
        for (auto t = s + 1; t <= rows.size(); ++t) {
            const auto next = t == rows.size() ? rows.back().y + 1 : rows[t].y;
            const auto gap = static_cast<std::uint64_t>(next - y);
            const auto delta = dp[t] - dp[s];
            const auto first_loss = delta / gap + (delta % gap != 0);
            limit = std::min(limit, first_loss - 1);
        }
        widths.push_back(right - left);
        limits.push_back(limit);
        bool keep = limit >= static_cast<std::uint64_t>(right - left);
        if (merge)
            for (std::size_t i = 0; i < s; ++i)
                if (widths[i] == widths[s] && limits[i] >= limit) keep = false;
        if (keep) result.emplace_back(s, limit);
    }
    return result;
}

void check_bound(std::size_t count, std::size_t n, std::uint32_t fee) {
    if (fee == 0) return;
    for (std::size_t h = 1; h <= n; ++h) {
        const auto q = (fee - 1) / h;
        const auto r = (2ULL * fee - 1) / h;
        if (r >= count) continue;
        CHECK(count <= h - 1 + (q + 1) * (r + 1) - q * (q + 1) / 2);
    }
}

template <bool merge = true> States compare(const Rows& rows, std::uint32_t fee) {
    const auto expected = baseline::quadratic(rows, fee);
    if constexpr (merge) CHECK(sketch::plan_frontier(rows, fee) == expected);
    std::vector<std::uint64_t> dp{0};
    States states;
    const std::span input(rows);
    auto observe = [&](std::size_t j, std::span<const sketch::detail::FrontierStart> live) {
        CHECK(j + 1 == dp.size() && j < rows.size());
        const auto prefix = input.first(j + 1);
        dp.push_back(baseline::quadratic(prefix, fee).cost);
        states.clear();
        for (const auto& s : live) states.emplace_back(s.index, s.limit);
        CHECK(states == reference(prefix, dp, merge));
        CHECK(live.size() <= 2ULL * fee);
        if constexpr (merge) check_bound(states.size(), prefix.size(), fee);
    };
    CHECK(sketch::detail::frontier_plan<merge>(rows, fee, observe) == expected);
    CHECK(dp.size() == rows.size() + 1);
    return states;
}

void check_futures(const Rows& rows, std::uint32_t fee, const States& states) {
    std::vector<bool> seen(rows.size()), kept(rows.size());
    for (const auto& s : states) kept[s.first] = true;
    // 两边都留了空位，往左和往右扩都能试到。
    for (int left = 0; left < 10; ++left) {
        for (int right = left + 1; right <= std::min(left + 5, 10); ++right) {
            Rows longer = rows;
            for (int k = 1; k <= 3; ++k) {
                longer.push_back({rows.back().y + k, left, right});
                const auto last = baseline::quadratic(longer, fee).starts.back();
                if (last < rows.size()) seen[last] = true;
            }
        }
    }
    CHECK(seen == kept);
}

void enumerate(Rows& rows) {
    for (std::uint32_t fee = 0; fee <= 3; ++fee) {
        compare<false>(rows, fee);
        const auto states = compare(rows, fee);
        if (!rows.empty() && rows.size() <= 3) check_futures(rows, fee, states);
    }
    if (rows.size() == 5) return;
    const int next = rows.empty() ? 0 : rows.back().y + 1;
    const int last = rows.empty() ? 0 : next + 1;
    for (int y = next; y <= last; ++y) {
        for (DirtyRow row : {DirtyRow{y, 4, 5}, {y, 5, 6}, {y, 4, 6}}) {
            rows.push_back(row);
            enumerate(rows);
            rows.pop_back();
        }
    }
}

void check_tight_family() {
    for (int f = 0; f <= 40; ++f) {
        Rows rows{{0, 0, 3}};
        for (int i = 1; i <= f; ++i) rows.push_back({i, 0, 2});
        for (int i = f + 1; i <= 2 * f; ++i) rows.push_back({i, 0, 1});
        const auto fee = static_cast<std::uint32_t>(f);
        CHECK(compare<false>(rows, fee).size() == 2 * fee);
        compare(rows, fee);
    }
}

void check_witnesses(const Rows& rows, std::uint32_t fee, const States& states) {
    for (auto [s, limit] : states) {
        Rows longer = rows;
        const int right = rows[s].right;
        for (std::uint32_t i = 0; i < fee; ++i)
            longer.push_back({longer.back().y + 1, right - static_cast<int>(limit), right});
        CHECK(baseline::quadratic(longer, fee).starts.back() == s);
        compare(longer, fee);
    }
}

void check_decreasing_widths() {
    const Rows example{{0, 3, 8}, {1, 3, 7}, {2, 3, 6}, {3, 3, 5}};
    const auto states = compare(example, 3);
    CHECK(states == States{{0, 5}, {1, 4}, {2, 4}, {3, 3}});
    check_witnesses(example, 3, states);
    for (int n = 2; n <= 64; ++n) {
        const int f = n * n / 4;
        const auto fee = static_cast<std::uint32_t>(f);
        Rows rows;
        States expected;
        for (int i = 0; i < n; ++i) {
            rows.push_back({i, f, f + n - i});
            const int limit = i == 0 ? n + (f - 1) / n : n - 1;
            expected.emplace_back(static_cast<std::size_t>(i), static_cast<std::uint64_t>(limit));
        }
        CHECK(compare(rows, fee) == expected);
        if (n <= 12) check_witnesses(rows, fee, expected);
    }
}

void check_canvas() {
    // 起点 3 要向左扩一格才有机会赢。贴住画布左边时就做不到了。
    Rows rows{{0, 0, 3}, {1, 0, 1}, {2, 0, 1}, {3, 0, 2}};
    CHECK(compare(rows, 3) == States{{0, 3}, {1, 2}, {3, 3}});
    for (int left = 0; left < 7; ++left) {
        for (int right = left + 1; right <= 7; ++right) {
            Rows longer = rows;
            for (int y = 4; y <= 6; ++y) longer.push_back({y, left, right});
            CHECK(baseline::quadratic(longer, 3).starts.back() != 3);
        }
    }
    for (auto& row : rows) {
        row.left += 3;
        row.right += 3;
    }
    for (int y = 4; y <= 6; ++y) rows.push_back({y, 2, 5});
    CHECK(baseline::quadratic(rows, 3).starts.back() == 3);
}

void check_boundaries() {
    CHECK(compare({{0, 0, 1}, {1, 0, 2}}, 2) == States{{0, 2}});
    CHECK(compare({{0, 0, 1}, {1, 0, 2}}, 3) == States{{0, 3}});
    CHECK(compare({{0, 0, 2}, {1, 0, 1}}, 1) == States{{0, 2}, {1, 1}});
    CHECK(compare({{0, 0, 1}, {1, 0, 3}, {2, 0, 4}}, 3) == States{{1, 4}, {2, 5}});
    constexpr int n = 1'000'000'000;
    constexpr auto fee = std::numeric_limits<std::uint32_t>::max();
    CHECK(compare({{n, 0, n}}, fee) == States{{0, 5'294'967'294ULL}});
    compare({{0, 0, n}, {n, n - 1, n}}, fee);
    compare({{0, 0, 1}, {n - 1, 0, 1}, {n, 0, 1}}, fee);
    try {
        sketch::plan_frontier(Rows{{1, 0, 2}, {1, 1, 2}}, 1);
        CHECK(false);
    } catch (const std::invalid_argument&) {
    }
}

void check_lower_bound() {
    for (int m = 2; m <= 32; m += 2) {
        for (const int fee :
             {36 * m * m * m, 36 * m * m * m + 1, 36 * (m + 2) * (m + 2) * (m + 2) - 1}) {
            const auto rows = baseline::alternating_rows(m, fee);
            const auto f = static_cast<std::uint32_t>(fee);
            const auto expected = baseline::quadratic(rows, f);
            CHECK(expected.starts.size() == rows.size());
            std::vector<std::uint64_t> dp{0};
            for (auto row : rows)
                dp.push_back(dp.back() + f + static_cast<unsigned>(row.right - row.left));
            CHECK(expected.cost == dp.back());
            const auto states = reference(rows, dp, true);
            CHECK(states.size() == rows.size());
            auto inspect = [&](std::size_t j, std::span<const sketch::detail::FrontierStart> live) {
                CHECK(live.size() == j + 1);
                if (j + 1 == rows.size()) {
                    for (std::size_t s = 0; s < live.size(); ++s) {
                        CHECK(states[s].first == live[s].index && states[s].second == live[s].limit);
                        const int i = static_cast<int>(s) % m, g = static_cast<int>(s) / m;
                        const auto min_width = static_cast<unsigned>(2 * fee / 3 - g + i);
                        CHECK(live[s].limit >= min_width);
                        if (i < m - 1) CHECK(live[s].limit == min_width);
                    }
                }
            };
            CHECK(sketch::detail::frontier_plan(rows, f, inspect) == expected);
        }
    }
}

void check_random() {
    std::mt19937 rng(889);
    for (int trial = 0; trial < 300; ++trial) {
        Rows rows;
        int y = 0;
        for (int i = 0; i < 32; ++i) {
            const int x = static_cast<int>(rng() % 20);
            rows.push_back({y, x, x + 1 + static_cast<int>(rng() % 20)});
            y += 1 + static_cast<int>(rng() % 5);
        }
        compare(rows, static_cast<std::uint32_t>(rng() % 256));
    }
}

}

int main() {
    Rows rows;
    enumerate(rows);
    check_tight_family();
    check_decreasing_widths();
    check_canvas();
    check_boundaries();
    check_lower_bound();
    check_random();
}
