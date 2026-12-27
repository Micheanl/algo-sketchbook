#include <sketch/frontier.hpp>
#include "../bench/upload.hpp"
#include "check.hpp"

#include <random>

using Rows = std::vector<sketch::DirtyRow>;

void compare(const Rows& rows, std::uint32_t fee) {
    const auto expected = baseline::quadratic(rows, fee);
    CHECK(sketch::detail::moving_edges(rows, fee) == expected);
    CHECK(sketch::plan_frontier(rows, fee) == expected);
    for (std::size_t i = 1; i < expected.starts.size(); ++i)
        CHECK(expected.starts[i - 1] < expected.starts[i]);
}

void enumerate(Rows& rows) {
    if (rows.size() >= 2)
        for (auto f : {0u, 1u, 3u, 4u, 12u, 256u, UINT32_MAX}) compare(rows, f);
    if (rows.size() == 6) return;
    const auto [y, l, r] = rows.back();
    for (int dy : {1, 2})
        for (int dx : {1, 2})
            for (int dr : {0, 1}) {
                rows.push_back({y + dy, l + dx, r + dr});
                enumerate(rows);
                rows.pop_back();
            }
}

int main() {
    CHECK(!sketch::detail::moving_edges(Rows{{0, 0, 1}, {1, 2, 3}, {2, 1, 4}}, 3));
    CHECK(!sketch::detail::moving_edges(Rows{{0, 0, 8}, {1, 1, 7}, {2, 2, 9}}, 3));
    Rows rows{{0, 0, 16}};
    enumerate(rows);
    std::mt19937 rng(1003);
    for (int t = 0; t < 400; ++t) {
        rows.clear();
        int l = 0, r = 500, y = 1;
        for (int i = 0; i < 64; ++i) {
            l += 1 + static_cast<int>(rng() % 5);
            r += static_cast<int>(rng() % 6);
            y += 1 + static_cast<int>(rng() % 5);
            rows.push_back({y, l, r});
        }
        auto fee = static_cast<std::uint32_t>(rng() % 1000);
        compare(rows, fee);
        for (auto& row : rows) row = {row.y, 1'000'000'000 - row.right, 1'000'000'000 - row.left};
        compare(rows, fee);
    }
}
