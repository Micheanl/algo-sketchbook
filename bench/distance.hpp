#pragma once

#include <sketch/distance.hpp>

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <optional>
#include <tuple>
#include <vector>

namespace baseline {

inline auto blockers(sketch::PixelMask mask) {
    std::vector<sketch::Pixel> result;
    int y = 0;
    for (const auto& row : mask) {
        int x = 0;
        for (char c : row) {
            if (c == '#') result.push_back({x, y});
            ++x;
        }
        ++y;
    }
    return result;
}

inline std::uint64_t separation2(sketch::Pixel a, sketch::Pixel b) {
    const auto dx = static_cast<std::uint64_t>(std::abs(std::int64_t{a.x} - b.x));
    const auto dy = static_cast<std::uint64_t>(std::abs(std::int64_t{a.y} - b.y));
    return dx * dx + dy * dy;
}

inline std::int64_t closest_blocker(sketch::Pixel p, const std::vector<sketch::Pixel>& blocked) {
    auto best = sketch::no_blocker;
    for (auto q : blocked) best = std::min(best, static_cast<std::int64_t>(separation2(p, q)));
    return best;
}

inline std::vector<std::int64_t> squared_distances(sketch::PixelMask mask) {
    const auto [w, h] = sketch::detail::mask_size(mask);
    const auto blocked = blockers(mask);
    std::vector<std::int64_t> result;
    result.reserve(static_cast<std::size_t>(w * h));
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) result.push_back(closest_blocker({x, y}, blocked));
    return result;
}

inline std::optional<sketch::Stamp> place_stamp(sketch::PixelMask mask, sketch::Pixel first,
                                                sketch::Pixel last, sketch::Pixel anchor) {
    const auto size = sketch::detail::mask_size(mask);
    sketch::detail::check_window(size, first, last);
    auto blocked = blockers(mask);
    for (int x = 0; x < size.x; ++x) {
        blocked.push_back({x, -1});
        blocked.push_back({x, size.y});
    }
    for (int y = 0; y < size.y; ++y) {
        blocked.push_back({-1, y});
        blocked.push_back({size.x, y});
    }
    const auto rank = [&](const sketch::Stamp& s) {
        return std::tuple{-s.clearance2, separation2(s.center, anchor), s.center.y, s.center.x};
    };
    std::optional<sketch::Stamp> best;
    for (int y = first.y; y < last.y; ++y) {
        for (int x = first.x; x < last.x; ++x) {
            const sketch::Stamp candidate{{x, y}, closest_blocker({x, y}, blocked)};
            if (candidate.clearance2 > 0 && (!best || rank(candidate) < rank(*best))) best = candidate;
        }
    }
    return best;
}

}
