#include <sketch/regular.hpp>
#include <sketch/frontier.hpp>
#include "../bench/stairs.hpp"
#include "../bench/upload.hpp"
#include "check.hpp"

namespace {

using sketch::DirtyRow;
using Rows = std::vector<DirtyRow>;
using Cost = std::uint64_t;
using sketch::UploadPlan;
using sketch::detail::certify_separate;
using sketch::detail::translated;

void check_translations() {
    CHECK(!translated({}, 3));
    CHECK(!translated(Rows{{0, 1, 3}}, 3));
    CHECK(!translated(Rows{{0, 1, 3}, {1, 1, 3}}, 3));
    CHECK(!translated(Rows{{0, 1, 3}, {1, 2, 5}}, 3));
    const Rows diagonal{{0, 0, 1}, {1, 1, 2}, {2, 2, 3}, {3, 3, 4}, {4, 4, 5}};
    CHECK(translated(diagonal, 4) == UploadPlan{21, {0, 2, 4}});
    CHECK(translated(diagonal, 6) == UploadPlan{25, {0, 3}});
    for (auto row : {DirtyRow{5, 4, 5}, {4, 3, 5}, {4, 4, 6}}) {
        auto changed = diagonal;
        changed.back() = row;
        CHECK(!translated(changed, 3));
    }

    for (int dx = -3; dx <= 3; ++dx) {
        for (int dy = 1; dy <= 3; ++dy) {
            if (dx == 0 && dy == 1) continue;
            for (int width = 1; width <= 4; ++width) {
                Rows rows;
                for (int i = 0; i < 32; ++i) {
                    const int left = 100 + i * dx;
                    rows.push_back({7 + i * dy, left, left + width});
                    if (i == 0) continue;
                    for (unsigned fee = 0; fee <= 50; ++fee)
                        CHECK(translated(rows, fee) == baseline::quadratic(rows, fee));
                }
            }
        }
    }
}

void check_moving_edges() {
    for (int dx = -2; dx <= 2; ++dx)
        for (int dr = -2; dr <= 2; ++dr) {
            if (dx == dr) continue;
            Rows rows;
            for (int y = 0; y < 32; ++y) {
                rows.push_back({y, 100 + dx * y, 300 + dr * y});
                if (y >= 2)
                    for (auto fee : {0u, 1u, 3u, 12u, 256u, UINT32_MAX})
                        CHECK(translated(rows, fee) == baseline::quadratic(rows, fee));
            }
        }
    const Rows gap{{0, 0, 2}, {2, 0, 3}, {4, 0, 4}};
    CHECK(!translated(gap, 3));
}

bool all_suffixes(const Rows& rows, std::uint32_t fee) {
    for (std::size_t j = 1; j < rows.size(); ++j) {
        Cost bound = 0, separate = static_cast<Cost>(rows[j].right - rows[j].left);
        for (std::size_t i = j; i > 0; --i) {
            const auto a = rows[i - 1], b = rows[i];
            const auto width = static_cast<Cost>(std::max(a.right, b.right) - std::min(a.left, b.left));
            bound += width * static_cast<Cost>(b.y - a.y);
            if (i == j) bound += width;
            separate += static_cast<Cost>(a.right - a.left) + fee;
            if (separate > bound) return false;
        }
    }
    return true;
}

void enumerate(Rows& rows) {
    for (unsigned fee = 0; fee <= 6; ++fee) {
        const bool certified = certify_separate(rows, fee);
        CHECK(certified == all_suffixes(rows, fee));
        const auto reference = baseline::quadratic(rows, fee);
        if (certified) CHECK(reference.starts.size() == rows.size());
        CHECK(sketch::plan_frontier(rows, fee) == reference);
    }
    if (rows.size() == 5) return;
    const auto first = rows.empty() ? 0 : rows.back().y + 1;
    for (int y = first; y <= first + int(!rows.empty()); ++y)
        for (int l = 0; l < 3; ++l)
            for (int r = l + 1; r <= 3; ++r) {
                rows.push_back({y, l, r});
                enumerate(rows);
                rows.pop_back();
            }
}

}

int main() {
    check_translations();
    check_moving_edges();
    Rows rows;
    enumerate(rows);
    CHECK(certify_separate(Rows{{0, 0, 1}, {1, 1, 2}}, 2));
    CHECK(!certify_separate(Rows{{0, 0, 1}, {1, 1, 2}, {2, 0, 1}}, 2));
    const Rows missed{{0, 0, 1}, {1, 1, 2}, {2, 0, 3}};
    CHECK(!certify_separate(missed, 2));
    CHECK(baseline::quadratic(missed, 2) == UploadPlan{11, {0, 1, 2}});
    constexpr int n = 1'000'000'000;
    for (const Rows& pair : {Rows{{0, 0, n}, {n, 0, n}}, Rows{{0, n - 1, n}, {n, 0, 1}}}) {
        CHECK(certify_separate(pair, UINT32_MAX));
        CHECK(translated(pair, UINT32_MAX) == baseline::quadratic(pair, UINT32_MAX));
    }
    constexpr int fee = 36 * 32 * 32 * 32;
    CHECK(certify_separate(baseline::alternating_rows(32, fee), fee));
}
