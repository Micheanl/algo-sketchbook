#include <sketch/frontier.hpp>
#include "../bench/upload.hpp"
#include "check.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace {
using Rows = std::vector<sketch::DirtyRow>;

struct Counts {
    std::size_t cases = 0;
    std::size_t witnesses = 0;
};

void verify(const Rows& rows, std::uint32_t fee, Counts& counts) {
    ++counts.cases;
    auto observe = [&](std::size_t j, auto live) {
        if (j + 1 != rows.size()) return;
        for (const auto& s : live) {
            // 原框左边多出来的部分，往右扩展就碰不到了。右边多出来时反过来。
            auto width = static_cast<int>(s.limit);
            auto left = s.right - width;
            for (auto i = s.index; i > 0; --i) {
                const auto earlier = rows[i - 1];
                if (earlier.left < s.left) {
                    left = s.left;
                    break;
                }
                if (earlier.right > s.right) break;
            }
            Rows extended = rows;
            for (std::uint32_t k = 0; k < fee; ++k)
                extended.push_back({extended.back().y + 1, left, left + width});
            CHECK(baseline::quadratic(extended, fee).starts.back() == s.index);
            ++counts.witnesses;
        }
    };
    CHECK(sketch::detail::frontier_plan(rows, fee, observe) == baseline::quadratic(rows, fee));
}

void enumerate(Rows& rows, Counts& counts) {
    for (std::uint32_t fee = 0; fee <= 6; ++fee) verify(rows, fee, counts);
    if (rows.size() == 4) return;
    const int prev = rows.back().y;
    for (int y = prev + 1; y <= prev + 3; ++y)
        for (int l = 8; l < 11; ++l)
            for (int r = l + 1; r <= 11; ++r) {
                rows.push_back({y, l, r});
                enumerate(rows, counts);
                rows.pop_back();
            }
}

}

int main() {
    Counts counts;
    for (int l = 8; l < 11; ++l)
        for (int r = l + 1; r <= 11; ++r) {
            Rows rows{{0, l, r}};
            enumerate(rows, counts);
        }
    CHECK(counts.cases == 259350);
    CHECK(counts.witnesses == 316652);
}
