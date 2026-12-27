#include <sketch/frontier.hpp>
#include "../bench/upload.hpp"
#include "check.hpp"

#include <random>

namespace {

using Rows = std::vector<sketch::DirtyRow>;
using sketch::UploadPlan;
using sketch::detail::directional_prefix;
using sketch::detail::swing;

constexpr int edge = 1'000'000'000;

UploadPlan compare(const Rows& rows, std::uint32_t fee) {
    auto expected = baseline::quadratic(rows, fee);
    CHECK(swing(rows, fee) == expected);
    CHECK(sketch::plan_frontier(rows, fee) == expected);
    return expected;
}

void counterexamples() {
    for (int scale : {1, 64}) {
        const auto fee = 4u * static_cast<unsigned>(scale);
        Rows rows{{0, 0, scale}, {1, scale, 4 * scale}};
        CHECK(compare(rows, fee) == UploadPlan{3ull * fee, {0, 1}});
        rows.push_back({2, 0, scale});
        CHECK(compare(rows, fee) == UploadPlan{4ull * fee, {0}});
        rows.back() = {2, 2 * scale, 4 * scale};
        rows.push_back({3, 0, scale});
        CHECK(compare(rows, fee).starts == std::vector<std::size_t>{0, 1, 3});
        rows.push_back({4, 0, 3 * scale});
        CHECK(compare(rows, fee) == UploadPlan{6ull * fee, {0}});
        compare(rows, fee - 1);
        compare(rows, fee + 1);
    }
}

void enumerate(Rows& rows) {
    if (!rows.empty())
        for (auto fee : {0u, 1u, 2u, 3u, 4u, 6u, 12u, 256u, UINT32_MAX}) compare(rows, fee);
    if (rows.size() == 5) return;
    const auto y = edge - 4 + static_cast<int>(rows.size());
    for (int l = edge - 3; l < edge; ++l) {
        for (int r = l + 1; r <= edge; ++r) {
            rows.push_back({y, l, r});
            enumerate(rows);
            rows.pop_back();
        }
    }
}

void quota() {
    Rows rows;
    for (int y = 0; y < 97; ++y) {
        const int x = y < 48 ? y : 96 - y;
        rows.push_back({y, x, x + 1});
    }
    CHECK(directional_prefix(rows));
    CHECK(compare(rows, UINT32_MAX).starts.size() == 1);
    rows.push_back({97, 1, 2});
    CHECK(!swing(rows, UINT32_MAX));
    CHECK(sketch::plan_frontier(rows, UINT32_MAX) == baseline::quadratic(rows, UINT32_MAX));
    ++rows.back().y;
    CHECK(!directional_prefix(rows));
    CHECK(sketch::plan_frontier(rows, 256) == baseline::quadratic(rows, 256));
}

void turns() {
    Rows rows;
    constexpr int rates[]{1, 2, 5, 3}, widths[]{6, 37, 213, 29};
    for (int y = 0; y < 384; ++y) {
        const int phase = y / 96;
        const int x = 40 + rates[phase] * std::min(y % 96, 96 - y % 96);
        rows.push_back({y, x, x + widths[phase] + y % 3});
    }
    CHECK(directional_prefix(rows));
    auto reflected = rows;
    for (auto& row : reflected) row = {row.y, edge - row.right, edge - row.left};
    CHECK(directional_prefix(reflected));
    for (auto fee : {4u, 12u, 255u, 256u, 257u}) CHECK(compare(rows, fee) == compare(reflected, fee));
    rows.clear();
    for (int i = 0; i < 96; ++i) {
        const int d = std::min(i, 96 - i);
        rows.push_back({i, 100 - d / 2, 104 + (d + 1) / 2});
    }
    CHECK(directional_prefix(rows));
    compare(rows, 256);
    for (auto& row : rows) row = {row.y, row.y % 2, 5 + row.y % 2};
    CHECK(!directional_prefix(rows));
    compare(rows, 256);
}

void differential() {
    std::mt19937 rng(43159);
    for (int i = 0; i < 500; ++i) {
        Rows rows;
        for (int y = 0; y < 96; ++y) {
            auto l = static_cast<int>(rng() % 12);
            auto r = l + 1 + static_cast<int>(rng() % 16);
            if (i % 2 == 0) r = edge - (r - l - 1);
            if (i % 3 == 0 && y % 2) {
                l = edge - 1;
                r = edge;
            }
            rows.push_back({y, l, r});
        }
        compare(rows, static_cast<std::uint32_t>(rng() % 513));
        compare(rows, UINT32_MAX);
    }
}

}

int main() {
    counterexamples();
    Rows rows;
    enumerate(rows);
    quota();
    turns();
    differential();
}
