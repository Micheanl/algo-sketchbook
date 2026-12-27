#pragma once

#include "raster.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <limits>
#include <optional>
#include <queue>
#include <span>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

namespace sketch {

struct Penalty {
    int turn = 2;
    int wall = 3;
};

struct Route {
    std::int64_t cost;
    std::vector<Pixel> pixels;
};

using Grid = std::span<const std::string>;

namespace detail {

inline constexpr std::array<Pixel, 4> steps{{{1, 0}, {0, 1}, {-1, 0}, {0, -1}}};

inline std::optional<Route> search(Grid rows, Pixel start, Pixel goal, Penalty fee, bool use_estimate,
                                   unsigned headings) {
    if (rows.empty() || rows.front().empty() || rows.size() > 500'000'000 / rows.front().size() ||
        fee.turn < 0 || fee.wall < 0)
        throw std::invalid_argument("invalid grid size or penalty");
    const auto width = static_cast<int>(rows.front().size());
    const auto height = static_cast<int>(rows.size());
    for (const auto& row : rows)
        if (row.size() != rows.front().size()) throw std::invalid_argument("ragged grid");

    auto inside = [&](Pixel p) { return p.x >= 0 && p.x < width && p.y >= 0 && p.y < height; };
    auto wall = [&](Pixel p) {
        return rows[static_cast<unsigned>(p.y)][static_cast<unsigned>(p.x)] == '#';
    };
    if (!inside(start) || !inside(goal) || wall(start) || wall(goal))
        throw std::invalid_argument("endpoint outside free space");

    if (start == goal) return Route{0, {start}};

    auto near_wall = [&](Pixel p) {
        return std::ranges::any_of(steps, [&](Pixel step) {
            const Pixel q{p.x + step.x, p.y + step.y};
            return inside(q) && wall(q);
        });
    };

    using Cost = std::int64_t;
    auto estimate = [&](Pixel p, unsigned heading) -> Cost {
        if (!use_estimate || p == goal) return 0;
        const int dx = std::abs(goal.x - p.x), dy = std::abs(goal.y - p.y);
        // 还有一截横路和一截竖路要走，至少得拐一次弯。
        const bool bend = heading % 2 == 0 ? dy != 0 : dx != 0;
        return Cost{dx} + dy + (bend ? fee.turn : 0);
    };

    auto state = [=](Pixel p, unsigned d) {
        return static_cast<unsigned>(p.y * width + p.x) * headings + d;
    };
    auto pixel = [=](unsigned id) {
        const int cell = static_cast<int>(id / headings);
        return Pixel{cell % width, cell / width};
    };
    const auto root = static_cast<unsigned>(width * height) * headings;
    std::vector<Cost> distance(root + 1, std::numeric_limits<Cost>::max());
    std::vector<unsigned> parent(root);
    using Entry = std::tuple<Cost, Cost, unsigned>;
    std::priority_queue<Entry, std::vector<Entry>, std::greater<>> queue;
    distance[root] = 0;
    queue.emplace(0, 0, root);

    while (!queue.empty()) {
        const auto [estimate_total, negative_cost, id] = queue.top();
        queue.pop();
        if (-negative_cost != distance[id]) continue;
        const Pixel p = id == root ? start : pixel(id);
        if (p == goal) {
            Route path{distance[id], {}};
            for (auto i = id; i != root; i = parent[i]) path.pixels.push_back(pixel(i));
            path.pixels.push_back(start);
            std::ranges::reverse(path.pixels);
            return path;
        }

        for (unsigned d = 0; d < 4; ++d) {
            const Pixel q{p.x + steps[d].x, p.y + steps[d].y};
            if (!inside(q) || wall(q)) continue;
            const auto heading = d % headings;
            const auto next = state(q, heading);
            Cost cost = distance[id] + 1;
            if (id != root && id % headings != heading) cost += fee.turn;
            if (cost >= distance[next]) continue;
            if (fee.wall && near_wall(q)) cost += fee.wall;
            if (cost >= distance[next]) continue;
            distance[next] = cost;
            parent[next] = id;
            // 估价相同就先走已经走得远的那条，空地图上能少绕很多圈。
            queue.emplace(cost + estimate(q, heading), -cost, next);
        }
    }
    return std::nullopt;
}

}

inline std::optional<Route> route(Grid rows, Pixel start, Pixel goal, Penalty fee = {}) {
    // 原路退回去只会多花钱，所以只分横着来和竖着来就够了。
    return detail::search(rows, start, goal, fee, true, 2);
}

}
