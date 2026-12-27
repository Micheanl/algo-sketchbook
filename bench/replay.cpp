#include "trace.hpp"
#include "measure.hpp"
#include "frames.hpp"
#include "stairs.hpp"
#include "../tests/check.hpp"
#include <sketch/frontier.hpp>

#include <inplace_vector>
#include <iostream>

namespace {
using namespace replay;
using namespace sketch;
using Input = std::span<const DirtyRow>;
using Solver = UploadPlan (*)(Input, std::uint32_t);

template <bool fixed = false, bool capped = false> UploadPlan eager(Input rows, std::uint32_t fee) {
    if constexpr (fixed || capped)
        if (fee > 3) return eager<>(rows, fee);
    using State = detail::FrontierStart;
    using List = std::conditional_t<fixed, std::inplace_vector<State, 5>, std::vector<State>>;
    return detail::frontier_plan<true, List, capped>(rows, fee, [](auto, auto) {});
}

using Options = detail::RunOptions;

template <Options options> UploadPlan scan(Input rows, std::uint32_t fee) {
    return detail::run_plan<options>(rows, fee, [](auto, auto, auto, auto) {});
}

void operations(std::string_view name, Batch inputs, std::uint32_t fee) {
    std::size_t n = 0, h_live = 0, h_scan = 0, r_live = 0, first = 0, second = 0, gap_caps = 0,
                runs = 0, visits = 0, peak = 0;
    for (const auto& rows : inputs) {
        n += rows.size();
        std::size_t before = 0;
        const auto h = detail::width_plan(rows, fee, [&](auto, auto count) {
            h_scan += before;
            h_live += count;
            before = count;
        });
        before = 0;
        const auto r = detail::frontier_plan(rows, fee, [&](auto j, auto live) {
            first += before;
            second += before + 1;
            if (j && rows[j].y != rows[j - 1].y + 1) gap_caps += before;
            r_live += live.size();
            before = live.size();
        });
        before = 0;
        const auto fast = detail::run_plan(rows, fee, [&](auto, auto, auto, auto pending) {
            ++runs;
            visits += before;
            peak = std::max(peak, pending.size());
            before = pending.size();
        });
        CHECK(h == r && r == fast);
    }
    std::cout << name << ',' << fee << ',' << inputs.size() << ',' << n << ',' << h_live << ','
              << h_scan << ',' << h_live - n << ',' << r_live << ',' << first << ',' << second << ','
              << second + gap_caps << ',' << runs << ',' << visits << ',' << peak << '\n';
}

void compare(std::string_view name, Batch inputs, std::uint32_t fee, bool counts) {
    if (counts) return operations(name, inputs, fee);
    std::vector<UploadPlan> answers;
    for (const auto& rows : inputs) answers.push_back(baseline::quadratic(rows, fee));
    auto trial = [&](std::string_view method, Solver solve) {
        for (std::size_t i = 0; i < inputs.size(); ++i) CHECK(solve(inputs[i], fee) == answers[i]);
        return Trial{method, [&, solve] {
                         for (auto& rows : inputs) keep(solve(rows, fee));
                     }};
    };
    measure(name, {trial("history", plan_uploads), trial("eager", eager<>),
                   trial("eager_fixed", eager<true>), trial("eager_shift", eager<false, true>),
                   trial("deferred", scan<Options{.group = false, .stack = false}>),
                   trial("grouped", scan<Options{.stack = false}>),
                   trial("fixed", scan<Options{.divide = true}>),
                   trial("no_runs", scan<Options{.group = false}>),
                   trial("grouped_h", scan<Options{.records = false}>), trial("fast", plan_frontier)});
}
}

int main(int argc, char** argv) {
    bool counts = false, synthetic = false;
    int arg = 1;
    while (arg < argc) {
        const std::string_view opt = argv[arg];
        if (opt == "--counts")
            counts = true;
        else if (opt == "--synthetic")
            synthetic = true;
        else
            break;
        ++arg;
    }
    if (!synthetic && arg == argc) throw std::invalid_argument("supply traces or --synthetic");
    if (counts)
        std::cout << "input,fee,frames,rows,h_live,h_visits,h_quotients,r_live,r_first,r_second,r_"
                     "quotients,runs,fast_visits,peak_pending\n";
    else
        header();
    if (synthetic) {
        frames([&](auto name, const auto& rows, auto fee) { compare(name, {&rows, 1}, fee, counts); });
        const auto alt = baseline::alternating_rows(32, 36 * 32 * 32 * 32);
        compare("alternating_32", {&alt, 1}, 36 * 32 * 32 * 32, counts);
    }
    for (; arg < argc; ++arg) {
        const std::filesystem::path path = argv[arg];
        auto inputs = read_frames(path);
        compare(path.stem().string(), inputs, 3, counts);
    }
}
