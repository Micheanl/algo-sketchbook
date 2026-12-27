#include "frames.hpp"
#include "../tests/check.hpp"
#include <iostream>

int main() {
    std::cout << "input,rows,fee,rectangles,cost,one_per_row,single_box,method,peak,total_live\n";
    frames([](std::string_view name, const auto& rows, auto fee) {
        const auto optimum = baseline::quadratic(rows, fee);
        std::uint64_t separate = 0;
        auto left = rows[0].left, right = rows[0].right;
        for (auto row : rows) {
            left = std::min(left, row.left);
            right = std::max(right, row.right);
            separate += static_cast<std::uint64_t>(row.right - row.left) + fee;
        }
        const auto box = static_cast<std::uint64_t>(right - left) *
                             static_cast<std::uint64_t>(rows.back().y - rows.front().y + 1) +
                         fee;
        CHECK(optimum.cost <= separate && optimum.cost <= box);
        auto stats = [&](auto method, auto solve) {
            std::size_t peak = 0, total = 0;
            auto result = solve([&](std::size_t, std::size_t count) {
                peak = std::max(peak, count);
                total += count;
            });
            CHECK(result == optimum);
            std::cout << name << ',' << rows.size() << ',' << fee << ',' << optimum.starts.size() << ','
                      << optimum.cost << ',' << separate << ',' << box << ',' << method << ',' << peak
                      << ',' << total << '\n';
        };
        stats("pelt", [&](auto count) { return baseline::pelt_plan(rows, fee, count); });
        stats("gap_aware", [&](auto count) { return baseline::pelt_plan<true>(rows, fee, count); });
        stats("latest",
              [&](auto count) { return sketch::detail::width_plan<false>(rows, fee, count); });
        stats("history", [&](auto count) { return sketch::detail::width_plan(rows, fee, count); });
    });
}
