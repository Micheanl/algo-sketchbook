#include "frames.hpp"
#include "measure.hpp"
#include "stairs.hpp"
#include "trace.hpp"
#include "../tests/check.hpp"
#include <sketch/frontier.hpp>
#include <iostream>
#include <charconv>
#include <string_view>

namespace {
using namespace sketch;
using namespace replay;
using Input = std::span<const DirtyRow>;
using Options = detail::RunOptions;
using Solver = UploadPlan (*)(Input, std::uint32_t);

template <Options mode> UploadPlan scan(Input rows, std::uint32_t fee) {
    return detail::run_plan<mode>(rows, fee, [](auto, auto, auto, auto) {});
}
#if !defined(RETIME) && !defined(MOVING) && !defined(TURN)
UploadPlan relative(Input rows, std::uint32_t fee) {
    return fee == 3 ? detail::relative_runs(rows) : scan<Options{}>(rows, fee);
}

UploadPlan pairs(Input rows, std::uint32_t fee) {
    if (fee == 3)
        if (auto plan = detail::short_plan(rows)) return std::move(*plan);
    return relative(rows, fee);
}

#endif

void profile(std::string_view name, Batch batch, std::uint32_t fee) {
    std::size_t runs = 0, rows = 0, h = 0, r = 0, eligible = 0, same = 0, drops = 0, linear = 0,
                uniform = 0, split = 0, full = 0;
    for (const auto& input : batch) {
        rows += input.size();
        auto shape = detail::translated(input, fee);
        if (shape)
            ++uniform;
        else if (fee == 3 && detail::short_plan(input))
            ++linear;
        else if (fee != 3 && detail::certify_separate(input, fee))
            ++split;
        else
            ++full;
        std::size_t before = 0;
        detail::run_plan<Options{.records = false}>(input, fee, [&](auto, auto, auto, auto live) {
            h += before;
            before = live.size();
        });
        std::vector<detail::RunStart> previous;
        std::uint64_t prefix = 0;
        std::size_t start = 0;
        detail::run_plan(input, fee, [&](auto end, auto cost, auto, auto live) {
            ++runs;
            r += previous.size();
            auto [y, l, right] = input[start];
            std::uint64_t last_width = 0, last_limit = 0;
            std::size_t kept = 0;
            for (auto s : previous) {
                auto w = static_cast<std::uint64_t>(std::max(s.right, right) - std::min(s.left, l));
                auto g = static_cast<std::uint64_t>(y - s.y);
                if (w > s.limit || s.prefix + w * g >= prefix) continue;
                auto limit = std::min(s.limit, (prefix - s.prefix - 1) / g);
                ++eligible;
                same += w == last_width;
                if (w == last_width && limit <= last_limit) {
                    ++drops;
                    continue;
                }
                last_width = w;
                last_limit = limit;
                CHECK(live[kept].index == s.index && live[kept].limit == limit);
                ++kept;
            }
            CHECK(kept + 1 == live.size());
            previous.assign(live.begin(), live.end());
            start = end + 1;
            prefix = cost;
        });
    }
    std::cout << name << ',' << fee << ',' << batch.size() << ',' << rows << ',' << runs << ',' << h
              << ',' << r << ',' << eligible << ',' << same << ',' << drops << ',' << uniform << ','
              << linear << ',' << split << ',' << full << '\n';
}

void compare(std::string_view name, Batch inputs, std::uint32_t fee, bool counts) {
    if (counts) return profile(name, inputs, fee);
    std::vector<UploadPlan> expected;
    for (auto& rows : inputs) expected.push_back(baseline::quadratic(rows, fee));
    auto trial = [&](std::string_view label, Solver solver) {
        for (std::size_t i = 0; i < inputs.size(); ++i) {
            if (solver(inputs[i], fee) != expected[i]) {
                std::cerr << name << " " << label << " frame " << i << "\n";
                CHECK(false);
            }
        }
        return Trial{label, [&, solver] {
                         for (auto& rows : inputs) keep(solver(rows, fee));
                     }};
    };
#if defined(CONFIRM)
    measure(name, {trial("G", scan<Options{.records = false}>),
                   trial("prior", detail::adaptive_plan<true, true, true>),
                   trial("first", detail::adaptive_plan<true, true, true, detail::Search::grouped>),
                   trial("new", plan_frontier)});
#elif defined(TURN)
    measure(name, {trial("G", scan<Options{.records = false}>),
                   trial("prior", detail::adaptive_plan<true, true, true>),
                   trial("reverse", detail::adaptive_plan<true, true, true, detail::Search::reverse>),
                   trial("guard", detail::adaptive_plan<true, true, true, detail::Search::guarded>),
                   trial("direct", detail::adaptive_plan<true, true, true, detail::Search::direct>),
                   trial("new", detail::adaptive_plan<true, true, true, detail::Search::grouped>)});
#elif defined(MOVING)
    measure(name, {trial("grouped_h", scan<Options{.records = false}>), trial("old_r", scan<Options{}>),
                   trial("before", detail::adaptive_plan<>),
                   trial("release", detail::adaptive_plan<true, true, true>)});
#elif defined(RETIME)
    measure(name, {trial("history", plan_uploads), trial("grouped_h", scan<Options{.records = false}>),
                   trial("old_r", scan<Options{}>), trial("frozen", detail::certified_plan),
                   trial("tiny", detail::adaptive_plan<true, false>),
                   trial("detect", detail::adaptive_plan<false, true>),
                   trial("final", detail::adaptive_plan<>)});
#else
    measure(name,
            {trial("history", plan_uploads), trial("grouped_h", scan<Options{.records = false}>),
             trial("old_r", scan<Options{}>), trial("same_space", scan<Options{.equal_space = true}>),
             trial("record", scan<Options{.short_record = true}>),
             trial("ties", scan<Options{.flat_tie = true}>),
             trial("simple", scan<Options{.short_record = true, .flat_tie = true}>),
             trial("small_h", scan<Options{.records = false, .flat_tie = true}>),
             trial("relative", relative), trial("pairs", pairs),
             trial("adaptive", detail::certified_plan)});
#endif
}

}
int main(int argc, char** argv) {
    bool counts = false, constructed = false;
    int i = 1;
    for (; i < argc; ++i) {
        std::string_view arg = argv[i];
        if (arg == "--counts")
            counts = true;
        else if (arg == "--synthetic")
            constructed = true;
        else
            break;
    }
    if (i == argc && !constructed) throw std::invalid_argument("supply traces or --synthetic");
    if (counts)
        std::cout << "input,fee,frames,rows,runs,h_visits,r_visits,eligible,same,drops,translation,"
                     "pairs,singletons,scan\n";
    else
        header();
    if (constructed) {
        frames([&](auto name, const auto& rows, auto fee) { compare(name, {&rows, 1}, fee, counts); });
        auto rows = baseline::alternating_rows(32, 36 * 32 * 32 * 32);
        compare("alternating_32", {&rows, 1}, 36 * 32 * 32 * 32, counts);
    }
    std::uint32_t fee = 3;
    std::size_t pairs = 0;
    for (; i < argc; ++i) {
        std::string_view arg = argv[i];
        if (arg.starts_with("--fee=")) {
            const auto end = arg.data() + arg.size();
            const auto [ptr, ec] = std::from_chars(arg.data() + 6, end, fee);
            if (ec != std::errc{} || ptr != end || fee == 0)
                throw std::invalid_argument("positive fee expected");
            continue;
        }
        if (arg.starts_with("--pairs=")) {
            const auto end = arg.data() + arg.size();
            const auto [ptr, ec] = std::from_chars(arg.data() + 8, end, pairs);
            if (ec != std::errc{} || ptr != end || !pairs)
                throw std::invalid_argument("positive pair count expected");
            continue;
        }
        const std::filesystem::path path = argv[i];
        const auto batch = read_frames(path, pairs);
        pairs = 0;
        compare(path.stem().string(), batch, fee, counts);
    }
}
