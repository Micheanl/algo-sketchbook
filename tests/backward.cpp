#include <sketch/frontier.hpp>
#include "../bench/upload.hpp"
#include "check.hpp"
#include <random>

using Rows = std::vector<sketch::DirtyRow>;
using namespace sketch::detail;

void verify(const Rows& rows, std::uint32_t fee) {
    const auto expected = baseline::quadratic(rows, fee);
    auto attempt = backward_runs(rows, fee);
    if (rows.size() <= 24) CHECK(attempt);
    if (attempt) CHECK(*attempt == expected);
    CHECK(sketch::plan_frontier(rows, fee) == expected);
    CHECK(adaptive_plan<true, true, true, Search::direct>(rows, fee) == expected);
}

void explore(Rows& rows) {
    for (unsigned fee : {1u, 3u, 4u, 12u, 256u, UINT32_MAX}) verify(rows, fee);
    if (rows.size() == 6) return;
    int y = rows.empty() ? 0 : rows.back().y + 1;
    for (auto next : {sketch::DirtyRow{y, 1, 3}, {y, 0, 1}, {y, 2, 3}, {y + 2, 1, 3}}) {
        rows.push_back(next);
        explore(rows);
        rows.pop_back();
    }
}

void must_reject(const Rows& rows) {
    for (unsigned f : {3u, 12u, 256u}) {
        try {
            sketch::plan_frontier(rows, f);
            CHECK(false);
        } catch (const std::invalid_argument&) {
        }
    }
}

int main() {
    Rows rows;
    explore(rows);
    CHECK(!backward_runs(Rows{{0, 1, 2}, {1, 1, 2}}, 0));
    std::mt19937 random(947);
    for (int trial = 0; trial < 300; ++trial) {
        rows.clear();
        int y = 0;
        while (rows.size() < 96) {
            int l = static_cast<int>(random() % 20), r = l + 1 + static_cast<int>(random() % 40);
            for (auto k = 2 + random() % 6; k; --k) rows.push_back({y++, l, r});
            y += static_cast<int>(random() % 3);
        }
        CHECK(early_repeat(rows));
        CHECK(try_grouped<Search::grouped>(rows, 12));
        CHECK(!try_grouped<Search::release>(rows, 12));
        CHECK(try_grouped<Search::release>(rows, 3));
        CHECK(!try_grouped<Search::release>(rows, 4));
        for (unsigned fee : {1u, 3u, 12u, 255u, 256u, 257u, UINT32_MAX}) verify(rows, fee);
    }
    rows.clear();
    for (int i = 0; i < 64; ++i) rows.push_back({i, 1 + (i / 2) % 2, 3});
    CHECK(!backward_runs(rows, 12));
    verify(rows, 12);
    rows.back().left = -1;
    must_reject(rows);
    rows.clear();
    for (int y = 999'999'960; y <= 1'000'000'000; ++y) rows.push_back({y, 0, 1'000'000'000});
    verify(rows, 3);
    rows.push_back({1'000'000'001, 0, 1'000'000'000});
    must_reject(rows);
    rows.back().y = 999'999'999;
    must_reject(rows);
    rows.back().y = INT32_MIN;
    must_reject(rows);
    rows.front().y = INT32_MAX;
    must_reject(rows);
}
