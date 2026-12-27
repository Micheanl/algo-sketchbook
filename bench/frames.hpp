#pragma once

#include "upload.hpp"
#include <random>
#include <string_view>

inline void frames(auto visit) {
    using Rows = std::vector<sketch::DirtyRow>;
    std::mt19937 rng(689);
    Rows bar, dots, diagonal, pulses, gaps, tight;
    for (int i = 0; i < 4096; ++i) {
        bar.push_back({i, 24, 40});
        const auto x = static_cast<int>(rng() % 4096);
        dots.push_back({i, x, x + 1});
        diagonal.push_back({i, i, i + 2});
        const int width[] = {1, 3, 4};
        const int left = (i / 3 % 2) * 32;
        pulses.push_back({i, left, left + width[i % 3]});
        gaps.push_back({4 * i, 0, 1});
    }
    visit("bar", bar, 3u);
    visit("dots", dots, 3u);
    visit("diagonal", diagonal, 3u);
    visit("pulses", pulses, 3u);
    visit("gaps", gaps, 3u);
    visit("diagonal_fee", diagonal, 256u);

    constexpr int fee = 1023;
    for (int i = 0; i <= 2 * fee + 1; ++i) tight.push_back({i, 0, i == 0 ? 3 : (i <= fee ? 2 : 1)});
    visit("tight", tight, static_cast<std::uint32_t>(fee));
}
