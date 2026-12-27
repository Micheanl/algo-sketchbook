#include <sketch/frontier.hpp>
#include "../bench/upload.hpp"
#include "check.hpp"
#include <random>

namespace {
using namespace sketch;
using Rows = std::vector<DirtyRow>;
using Input = std::span<const DirtyRow>;
using Options = detail::RunOptions;

struct Pending {
    std::size_t last;
    std::uint64_t price;
    std::uint32_t cut;
    std::vector<std::pair<std::uint32_t, std::uint64_t>> entries;
    bool operator==(const Pending&) const = default;
};

template <Options opts> std::vector<Pending> trace(Input rows, std::uint32_t fee) {
    std::vector<Pending> result;
    auto collect = [&](std::size_t last, std::uint64_t price, std::uint32_t cut, auto live) {
        Pending state{last, price, cut, {}};
        for (const auto& s : live) state.entries.emplace_back(s.index, s.limit);
        result.push_back(std::move(state));
    };
    detail::run_plan<opts>(rows, fee, collect);
    return result;
}

void check(Input rows, std::uint32_t fee) {
    auto expected = baseline::quadratic(rows, fee);
    CHECK(plan_frontier(rows, fee) == expected);
    if (fee == 3) CHECK(detail::relative_runs(rows) == expected);
    if (fee > 0 && fee <= 256) {
        CHECK(trace<Options{}>(rows, fee) ==
              trace<Options{.short_record = true, .flat_tie = true}>(rows, fee));
        CHECK(trace<Options{}>(rows, fee) ==
              trace<Options{.flat_tie = true, .narrow = true}>(rows, fee));
    }
}

void equal_spans() {
    const Rows prune{{0, 0, 2}, {1, 0, 3}, {2, 0, 1}};
    const Rows keep{{0, 0, 1}, {1, 0, 3}, {2, 0, 2}};
    const Rows four{{0, 0, 2}, {1, 0, 4}, {2, 0, 1}};
    CHECK(trace<Options{}>(prune, 3).back().entries.size() == 2);
    CHECK(trace<Options{}>(keep, 3).back().entries.size() == 3);
    CHECK(trace<Options{}>(four, 4).back().entries.size() == 2);
    check(prune, 3);
    check(keep, 3);
    check(four, 4);
}

void alternating() {
    for (int offset = 0; offset < 4; ++offset) {
        Rows rows;
        for (int i = 0; i < 65; ++i) {
            int x = (i + offset) % 4;
            rows.push_back({i, x, 5 + ((i + 1) % 2)});
            check(rows, 3);
        }
    }
}

void enumerate(Rows& rows) {
    check(rows, 3);
    if (rows.size() == 6) return;
    const auto y = static_cast<int>(rows.size());
    for (int l = 0; l < 3; ++l)
        for (int r = l + 1; r <= 3; ++r) {
            rows.push_back({y, l, r});
            enumerate(rows);
            rows.pop_back();
        }
}
}

int main() {
    equal_spans();
    alternating();
    Rows rows;
    enumerate(rows);
    std::mt19937 rng(498);
    for (auto fee : {1u, 2u, 3u, 4u, 12u, 128u, 256u, 257u, UINT32_MAX}) {
        for (int t = 0; t < 350; ++t) {
            rows.clear();
            int y = 0;
            for (int j = 0; j < 50; ++j) {
                const int l = static_cast<int>(rng() % 8);
                rows.push_back({y, l, l + 1 + static_cast<int>(rng() % 9)});
                y += 1 + static_cast<int>(rng() % 3);
            }
            check(rows, fee);
        }
    }
}
