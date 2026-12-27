#include <sketch/upload.hpp>
#include "../bench/upload.hpp"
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
using sketch::UploadPlan;
using Rows = std::vector<DirtyRow>;

UploadPlan partitions(std::span<const DirtyRow> rows, std::uint32_t fee) {
    if (rows.empty()) return {0, {}};
    UploadPlan best{std::numeric_limits<std::uint64_t>::max(), {}};
    const auto ways = 1U << (rows.size() - 1);
    for (unsigned cuts = 0; cuts < ways; ++cuts) {
        UploadPlan plan{0, {}};
        for (std::size_t i = 0; i < rows.size();) {
            plan.starts.push_back(i);
            auto [y, left, right] = rows[i];
            while (i + 1 < rows.size() && !(cuts & (1U << i))) {
                ++i;
                left = std::min(left, rows[i].left);
                right = std::max(right, rows[i].right);
            }
            const auto height = static_cast<std::uint64_t>(rows[i].y - y + 1);
            plan.cost += fee + height * static_cast<std::uint64_t>(right - left);
            ++i;
        }
        // 越靠后的切口占越高的位。同价时，后枚举到的方案正好胜出。
        if (plan.cost <= best.cost) best = std::move(plan);
    }
    return best;
}

std::size_t survivors(std::span<const DirtyRow> rows, std::span<const std::uint64_t> prefix) {
    auto left = rows.back().left, right = rows.back().right;
    std::size_t count = 0;
    for (std::size_t end = rows.size(); end > 0; --end) {
        const auto i = end - 1;
        left = std::min(left, rows[i].left);
        right = std::max(right, rows[i].right);
        const auto width = static_cast<std::uint64_t>(right - left);
        bool dominated = false;
        for (auto t = i + 1; t < rows.size(); ++t) {
            const auto gap = static_cast<std::uint64_t>(rows[t].y - rows[i].y);
            if (prefix[t] - prefix[i] <= width * gap) {
                dominated = true;
                break;
            }
        }
        if (!dominated) ++count;
    }
    return count;
}

auto compare(std::span<const DirtyRow> rows, std::uint32_t fee) {
    const auto expected = baseline::quadratic(rows, fee);
    CHECK(baseline::pelt(rows, fee) == expected);
    CHECK(baseline::gap_aware(rows, fee) == expected);
    CHECK(baseline::latest(rows, fee) == expected);
    CHECK(sketch::plan_uploads(rows, fee) == expected);

    std::vector<std::uint64_t> prefix;
    std::size_t last = 0;
    const auto observe = [&](std::size_t j, std::size_t live) {
        CHECK(j == prefix.size() && j < rows.size());
        prefix.push_back(baseline::quadratic(rows.first(j), fee).cost);
        CHECK(live == survivors(rows.first(j + 1), prefix));
        CHECK(live <= 2ULL * fee + 1);
        last = live;
    };
    CHECK(sketch::detail::width_plan(rows, fee, observe) == expected);
    CHECK(prefix.size() == rows.size());
    return std::pair{expected, last};
}

void enumerate(Rows& rows) {
    for (std::uint32_t fee = 0; fee <= 3; ++fee)
        CHECK(compare(rows, fee).first == partitions(rows, fee));
    if (rows.size() == 5) return;
    const int next = rows.empty() ? 0 : rows.back().y + 1;
    const int last = rows.empty() ? 0 : next + 1;
    for (int y = next; y <= last; ++y) {
        for (DirtyRow row : {DirtyRow{y, 0, 1}, {y, 1, 2}, {y, 0, 2}}) {
            rows.push_back(row);
            enumerate(rows);
            rows.pop_back();
        }
    }
}

void sharp_bound() {
    for (int f = 0; f <= 64; ++f) {
        const auto fee = static_cast<std::uint32_t>(f);
        for (int b = 2; b <= 7; ++b) {
            Rows rows{{0, 0, b + 1}};
            for (int y = 1; y <= f; ++y) rows.push_back({y, 0, b});
            for (int y = f + 1; y <= 2 * f + 1; ++y) rows.push_back({y, 0, b - 1});
            const auto [plan, live] = compare(rows, fee);
            CHECK(live == 2ULL * fee + 1);
            CHECK(plan.cost == static_cast<std::uint64_t>(2 * (f + 1) * b + 2 * f));
            std::vector<std::size_t> starts{0, 1};
            if (f) starts.push_back(fee + 1);
            CHECK(plan.starts == starts);
        }
    }
}

void check_boundaries() {
    CHECK(compare(Rows{{0, 0, 1}, {1, 0, 3}, {2, 0, 4}}, 3).first == UploadPlan{15, {0, 1}});
    CHECK(compare(Rows{{0, 0, 1}, {4, 0, 1}, {8, 0, 1}}, 3).first == UploadPlan{12, {0, 1, 2}});
    constexpr auto fee = std::numeric_limits<std::uint32_t>::max();
    constexpr int n = 1'000'000'000;
    CHECK(compare(Rows{{0, 0, n}, {n, 0, n}}, fee).first == UploadPlan{10'589'934'590ULL, {0, 1}});
    CHECK(compare(Rows{{n - 1, 0, n}, {n, 0, n}}, fee).first == UploadPlan{6'294'967'295ULL, {0}});
}

void check_invalid() {
    auto rejects = [](const Rows& rows) {
        try {
            sketch::plan_uploads(rows, 0);
            CHECK(false);
        } catch (const std::invalid_argument&) {
        }
    };
    rejects({{-1, 0, 1}});
    rejects({{1'000'000'001, 0, 1}});
    rejects({{0, -1, 1}});
    rejects({{0, 0, 1'000'000'001}});
    rejects({{0, 1, 1}});
    rejects({{0, 2, 1}});
    rejects({{1, 0, 1}, {1, 1, 2}});
    rejects({{1, 0, 1}, {0, 0, 1}});
}

void check_random() {
    std::mt19937 rng(272);
    for (int trial = 0; trial < 500; ++trial) {
        Rows rows;
        int y = 0;
        const auto count = 6 + rng() % 60;
        for (unsigned i = 0; i < count; ++i) {
            const int left = static_cast<int>(rng() % 24);
            rows.push_back({y, left, left + 1 + static_cast<int>(rng() % 32)});
            y += 1 + static_cast<int>(rng() % 5);
        }
        compare(rows, static_cast<std::uint32_t>(rng() % 512));
    }
}

}

int main() {
    Rows rows;
    enumerate(rows);
    check_boundaries();
    check_invalid();
    sharp_bound();
    check_random();
}
