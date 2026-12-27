#include <sketch/frontier.hpp>
#include "../bench/upload.hpp"
#include "check.hpp"

#include <climits>
#include <cstdint>
#include <random>
#include <stdexcept>
#include <vector>

namespace {

using Rows = std::vector<sketch::DirtyRow>;

bool compare(const Rows& rows) {
    const auto expected = baseline::quadratic(rows, 3);
    const auto short_plan = sketch::detail::short_plan(rows);
    if (short_plan) CHECK(*short_plan == expected);
    CHECK(sketch::detail::relative_runs(rows) == expected);
    CHECK(sketch::detail::certified_plan(rows, 3) == expected);
    CHECK(sketch::plan_frontier(rows, 3) == expected);
    return short_plan.has_value();
}

void enumerate(Rows& rows) {
    compare(rows);
    if (rows.size() == 5) return;
    const int first = rows.empty() ? 0 : rows.back().y + 1;
    const int last = rows.empty() ? 0 : first + 2;
    for (int y = first; y <= last; ++y)
        for (int left = 0; left < 3; ++left)
            for (int right = left + 1; right <= 3; ++right) {
                rows.push_back({y, left, right});
                enumerate(rows);
                rows.pop_back();
            }
}

void check_cuts() {
    const Rows apart{{0, 0, 1}, {1, 2, 3}, {2, 6, 7}};
    CHECK(sketch::detail::certified_plan(apart, 1) == sketch::UploadPlan{6, {0, 1, 2}});
    CHECK(sketch::plan_frontier(apart, 1) == sketch::UploadPlan{6, {0, 1, 2}});
    const Rows tied{{0, 0, 1}, {4, 0, 1}, {8, 0, 1}, {12, 0, 1}};
    CHECK(compare(tied));
    CHECK(sketch::detail::short_plan(tied) == sketch::UploadPlan{16, {0, 1, 2, 3}});
    CHECK(!compare({{0, 0, 4}, {1, 0, 1}, {2, 0, 1}, {3, 0, 1}}));
    CHECK(!compare({{0, 0, 2}, {1, 0, 4}, {2, 0, 1}, {3, 0, 3}}));

    Rows prefix;
    for (int y = 0; y < 1024; ++y) prefix.push_back({y, y, y + 2});
    CHECK(compare(prefix));
    prefix.push_back({1024, 0, 4});
    prefix.push_back({1025, 0, 1});
    prefix.push_back({1026, 0, 1});
    CHECK(compare(prefix));
    prefix.push_back({1027, 0, 1});
    CHECK(!compare(prefix));
}

void check_extremes() {
    constexpr int n = 1'000'000'000;
    const Rows corners{{0, 0, n}, {1, 1, n}, {n - 1, 0, n}, {n, 0, n - 1}};
    compare(corners);
    compare({{0, 0, n}, {1, 0, n}, {2, 0, n}, {3, 0, n}, {n, n - 1, n}});
    for (auto fee : {0U, 1U, 2U, 4U, UINT32_MAX})
        CHECK(sketch::plan_frontier(corners, fee) == baseline::quadratic(corners, fee));
}

void check_invalid() {
    auto rejects = [](auto call) {
        try {
            call();
            CHECK(false);
        } catch (const std::invalid_argument&) {
        }
    };
    for (auto row : {sketch::DirtyRow{-1, 0, 1},
                     {INT_MIN, 0, 1},
                     {3, -1, 1},
                     {3, INT_MIN, INT_MAX},
                     {2, 0, 1},
                     {3, 2, 2},
                     {3, 2, 1},
                     {3, 0, INT_MAX},
                     {INT_MAX, 0, 1}}) {
        const Rows rows{{0, 0, 1}, {1, 3, 4}, {2, 6, 7}, row};
        rejects([&] { sketch::detail::short_plan(rows); });
        rejects([&] { sketch::detail::relative_runs(rows); });
        rejects([&] { sketch::plan_frontier(rows, 3); });
    }
    const Rows late{{0, 0, 1}, {1, 0, 1}, {2, 0, 1}, {3, -1, 2}};
    rejects([&] { sketch::plan_frontier(late, 3); });
}

void check_random() {
    std::mt19937 rng(3739);
    for (int trial = 0; trial < 2000; ++trial) {
        Rows rows;
        int y = trial % 2 ? 0 : 999'999'000;
        const int base = trial % 3 ? 0 : 999'999'000;
        for (int i = 0; i < 48; ++i) {
            const int x = static_cast<int>(rng() % 12);
            rows.push_back({y, x, base + x + 1 + static_cast<int>(rng() % 8)});
            y += 1 + static_cast<int>(rng() % 4);
        }
        compare(rows);
    }
}

}

int main() {
    Rows rows;
    enumerate(rows);
    check_cuts();
    check_extremes();
    check_invalid();
    check_random();
}
