#include "../trace.hpp"
#include "../upload.hpp"
#include "../../tests/check.hpp"
#include <sketch/frontier.hpp>

#include <iostream>

using namespace sketch::detail;

int main(int argc, char** argv) {
    CHECK(argc == 5);
    const auto pairs = static_cast<unsigned>(std::stoul(argv[1]));
    const auto fee = static_cast<unsigned>(std::stoul(argv[2]));
    const auto batch = replay::read_frames(argv[3], pairs);
    CHECK(batch.size() == pairs);
    unsigned empty = 0, tiny = 0, attempts = 0, completed = 0, turns = 0, done = 0;
    std::size_t lines = 0;
    std::uint64_t total = 0;
    for (auto& rows : batch) {
        const auto expected = baseline::quadratic(rows, fee);
        CHECK(sketch::plan_frontier(rows, fee) == expected);
        lines += rows.size();
        total += expected.cost;
        if (rows.empty()) ++empty;
        if (rows.size() <= tiny_limit) {
            ++tiny;
            continue;
        }
        if (std::string_view(argv[4]) == "first" ? try_grouped<Search::grouped>(rows, fee)
                                                 : try_grouped<Search::release>(rows, fee)) {
            ++attempts;
            if (auto p = backward_runs(rows, fee)) {
                CHECK(*p == expected);
                ++completed;
                continue;
            }
        }
        if (fee <= 3 || translated(rows, fee) || check_rows(rows) || certify_separate(rows, fee) ||
            moving_edges(rows, fee) || !directional_prefix(rows))
            continue;
        ++turns;
        if (auto p = swing(rows, fee)) {
            CHECK(*p == expected);
            ++done;
        }
    }
    std::cout << pairs << ',' << empty << ',' << lines << ',' << tiny << ',' << attempts << ','
              << completed << ',' << turns << ',' << done << ',' << total << '\n';
}
