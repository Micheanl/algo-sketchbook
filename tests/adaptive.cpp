#include <sketch/frontier.hpp>
#include "../bench/upload.hpp"
#include "check.hpp"
#include <random>

using namespace sketch;
using Rows = std::vector<DirtyRow>;

static void verify(const Rows& rows, std::uint32_t fee) {
    auto full = baseline::quadratic(rows, fee);
    CHECK(plan_frontier(rows, fee) == full);
    CHECK(detail::adaptive_plan<true, true, true, detail::Search::grouped>(rows, fee) == full);
    CHECK(detail::adaptive_plan<true, true, true, detail::Search::direct>(rows, fee) == full);
    CHECK(detail::adaptive_plan<true, false>(rows, fee) == full);
    CHECK(detail::adaptive_plan<false, true>(rows, fee) == full);
    CHECK(detail::certified_plan(rows, fee) == full);
    CHECK(detail::run_plan(rows, fee, [](auto, auto, auto, auto) {}) == full);
}

int main() {
    Rows repeated(32, {0, 0, 8});
    for (int i = 0; i < 32; ++i) repeated[static_cast<unsigned>(i)].y = i;
    CHECK(detail::try_grouped<detail::Search::release>(repeated, 3));
    CHECK(!detail::try_grouped<detail::Search::release>(repeated, 4));
    std::mt19937 rng(488);
    for (int len : {1, 2, 4, 7, 12, 23, 24, 25, 26, 50, 101}) {
        for (int trial = 0; trial < 48; ++trial) {
            Rows rows;
            int y = 0;
            for (int i = 0; i < len; ++i) {
                const auto x = static_cast<int>(rng() % 9);
                const auto r = x + 1 + static_cast<int>(rng() % 5);
                if (i && trial % 3 == 0 && i % 4)
                    rows.push_back({y, rows.back().left, rows.back().right});
                else
                    rows.push_back({y, x, r});
                y += trial % 2 ? 1 : 1 + static_cast<int>(rng() % 4);
            }
            for (auto f : {0u, 1u, 2u, 3u, 4u, 12u, 255u, 256u, 257u, UINT32_MAX}) verify(rows, f);
        }
    }

    CHECK(plan_frontier(Rows{{0, 0, 1}, {1, 3, 4}}, 3) == UploadPlan{8, {0, 1}});
    CHECK(plan_frontier(Rows{{0, 0, 1}, {1, 2, 3}}, 3) == UploadPlan{8, {0, 1}});
    Rows rows;
    for (int y = 0; y < 100; ++y) rows.push_back({y, y % 2, 8 + y % 3});
    for (unsigned f : {1u, 2u, 3u, 12u, 256u, 512u}) verify(rows, f);
    rows.back().right = -1;
    for (unsigned f : {0u, 1u, 2u, 3u, 4u, 12u, UINT32_MAX}) {
        try {
            plan_frontier(rows, f);
            CHECK(false);
        } catch (const std::invalid_argument&) {
        }
    }
}
