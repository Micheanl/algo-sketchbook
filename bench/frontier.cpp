#include "frames.hpp"
#include "stairs.hpp"
#include "measure.hpp"
#include "../tests/check.hpp"
#include <sketch/frontier.hpp>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <type_traits>

namespace {

using Rows = std::vector<sketch::DirtyRow>;
using Batch = std::span<const Rows>;

std::vector<Rows> read_frames(const std::filesystem::path& file) {
    std::ifstream input(file);
    std::vector<Rows> batch;
    int previous = -1, id;
    while (input >> id) {
        sketch::DirtyRow row{};
        if (id < 0 || id < previous || !(input >> row.y >> row.left >> row.right))
            throw std::invalid_argument("invalid frame trace");
        if (previous != id) batch.emplace_back();
        batch.back().push_back(row);
        previous = id;
    }
    if (!input.eof() || batch.empty()) throw std::invalid_argument("unreadable or empty frame trace");
    return batch;
}

auto boundary(const Rows& rows, std::uint32_t fee) {
    return sketch::detail::frontier_plan<false>(rows, fee, [](auto, auto) {});
}

void compare(std::string_view name, Batch inputs, std::uint32_t fee, bool counts) {
    for (const auto& rows : inputs) {
        const auto plan = baseline::quadratic(rows, fee);
        CHECK(plan == baseline::pelt(rows, fee));
        CHECK(plan == baseline::gap_aware(rows, fee));
        CHECK(plan == baseline::latest(rows, fee));
        CHECK(plan == sketch::plan_uploads(rows, fee));
        CHECK(plan == boundary(rows, fee));
        CHECK(plan == sketch::plan_frontier(rows, fee));
    }

    if (counts) {
        auto report = [&](auto method, auto solve) {
            std::size_t sum = 0, peak = 0, n = 0, pieces = 0;
            std::uint64_t cost = 0, individual = 0;
            for (const auto& rows : inputs) {
                n += rows.size();
                for (auto row : rows)
                    individual += static_cast<std::uint64_t>(row.right - row.left) + fee;
                auto plan = solve(rows, [&](std::size_t, auto value) {
                    std::size_t count;
                    if constexpr (std::is_integral_v<decltype(value)>)
                        count = value;
                    else
                        count = value.size();
                    sum += count;
                    peak = std::max(peak, count);
                });
                pieces += plan.starts.size();
                cost += plan.cost;
            }
            std::cout << name << ',' << method << ',' << fee << ',' << inputs.size() << ',' << n << ','
                      << pieces << ',' << cost << ',' << individual << ',' << sum << ',' << peak
                      << '\n';
        };
        report("pelt",
               [&](auto& rows, auto observe) { return baseline::pelt_plan(rows, fee, observe); });
        report("gap_aware",
               [&](auto& rows, auto observe) { return baseline::pelt_plan<true>(rows, fee, observe); });
        report("latest", [&](auto& rows, auto observe) {
            return sketch::detail::width_plan<false>(rows, fee, observe);
        });
        report("history", [&](auto& rows, auto observe) {
            return sketch::detail::width_plan(rows, fee, observe);
        });
        report("boundary", [&](auto& rows, auto observe) {
            return sketch::detail::frontier_plan<false>(rows, fee, observe);
        });
        report("frontier", [&](auto& rows, auto observe) {
            return sketch::detail::frontier_plan(rows, fee, observe);
        });
        return;
    }
    auto batch = [&](auto solve) {
        for (const auto& rows : inputs) keep(solve(rows, fee));
    };
    measure(name, {{"quadratic", [&] { batch(baseline::quadratic); }},
                   {"pelt", [&] { batch(baseline::pelt); }},
                   {"gap_aware", [&] { batch(baseline::gap_aware); }},
                   {"latest", [&] { batch(baseline::latest); }},
                   {"history", [&] { batch(sketch::plan_uploads); }},
                   {"boundary", [&] { batch(boundary); }},
                   {"frontier", [&] { batch(sketch::plan_frontier); }}});
}

}

int main(int argc, char** argv) {
    int arg = 1;
    const bool counts = argc > 1 && std::string_view(argv[1]) == "--counts";
    if (counts) {
        ++arg;
        std::cout << "input,method,fee,frames,rows,groups,cost,one_per_row,total_live,peak\n";
    } else
        header();

    frames([&](auto name, const auto& rows, auto fee) { compare(name, Batch{&rows, 1}, fee, counts); });
    for (int fee : {3, 15, 63, 255, 1023}) {
        Rows rows;
        for (int y = 0; y < 4096; ++y) {
            const int block = y / (2 * fee + 1), pos = y % (2 * fee + 1);
            const int x = block % 2 * (fee + 3);
            rows.push_back({y, x, x + (pos == 0 ? 3 : (pos <= fee ? 2 : 1))});
        }
        compare("blocks_" + std::to_string(fee), Batch{&rows, 1}, static_cast<std::uint32_t>(fee),
                counts);
    }
    Rows descent;
    for (int i = 0; i < 256; ++i) descent.push_back({i, 16384, 16384 + 256 - i});
    compare("descent", Batch{&descent, 1}, 16384, counts);
    for (int m : {4, 8, 16, 32, 48}) {
        const int fee = 36 * m * m * m;
        const auto rows = baseline::alternating_rows(m, fee);
        compare("alternating_" + std::to_string(m), Batch{&rows, 1}, static_cast<std::uint32_t>(fee),
                counts);
    }
    for (; arg < argc; ++arg) {
        const std::filesystem::path path = argv[arg];
        const auto batch = read_frames(path);
        compare(path.stem().string(), batch, 3, counts);
    }
}
