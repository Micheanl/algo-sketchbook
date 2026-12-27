#include <sketch/route.hpp>
#include "../bench/route.hpp"
#include "check.hpp"

#include <climits>
#include <inplace_vector>
#include <random>

using namespace sketch;
using Board = std::vector<std::string>;

char tile(Grid map, int x, int y) { return map[static_cast<unsigned>(y)][static_cast<unsigned>(x)]; }

std::int64_t score(Grid map, std::span<const Pixel> path, Penalty fee) {
    std::int64_t cost = 0;
    const int h = static_cast<int>(map.size()), w = static_cast<int>(map.front().size());
    for (std::size_t i = 1; i < path.size(); ++i) {
        const auto [x, y] = path[i];
        CHECK(x >= 0 && x < w && y >= 0 && y < h && tile(map, x, y) != '#');
        const auto [px, py] = path[i - 1];
        CHECK(std::abs(x - px) + std::abs(y - py) == 1);
        ++cost;
        if (i > 1 && (x - px != px - path[i - 2].x || y - py != py - path[i - 2].y)) cost += fee.turn;
        if ((x && tile(map, x - 1, y) == '#') || (x + 1 < w && tile(map, x + 1, y) == '#') ||
            (y && tile(map, x, y - 1) == '#') || (y + 1 < h && tile(map, x, y + 1) == '#'))
            cost += fee.wall;
    }
    return cost;
}

auto brute_force(Grid map, Penalty fee) {
    std::optional<std::int64_t> best;
    std::inplace_vector<Pixel, 9> path{{0, 0}};
    auto visit = [&](this auto&& self) -> void {
        const auto p = path.back();
        if (p == Pixel{2, 2}) {
            const auto cost = score(map, path, fee);
            if (!best || cost < *best) best = cost;
            return;
        }
        for (int y = 0; y < 3; ++y) {
            for (int x = 0; x < 3; ++x) {
                if (std::abs(x - p.x) + std::abs(y - p.y) != 1 || tile(map, x, y) == '#') continue;
                if (std::ranges::contains(path, Pixel{x, y})) continue;
                path.push_back({x, y});
                self();
                path.pop_back();
            }
        }
    };
    visit();
    return best;
}

void compare(Grid map, Pixel a, Pixel b, Penalty fee) {
    auto cost = [&](const std::optional<Route>& path) -> std::optional<std::int64_t> {
        if (!path) return std::nullopt;
        CHECK(!path->pixels.empty());
        CHECK(path->pixels.front() == a && path->pixels.back() == b);
        CHECK(score(map, path->pixels, fee) == path->cost);
        return path->cost;
    };
    const auto best = cost(route(map, a, b, fee));
    CHECK(best == cost(baseline::route(map, a, b, fee)));
    CHECK(best == cost(baseline::two_axes(map, a, b, fee)));
    if (map.size() == 3 && map.front().size() == 3 && a == Pixel{0, 0} && b == Pixel{2, 2})
        CHECK(best == brute_force(map, fee));
}

int main() {
    const Board alley{".......", "..###..", ".......", ".......", "......."};
    CHECK(route(alley, {0, 2}, {6, 2}, {2, 0})->cost == 6);
    auto detour = route(alley, {0, 2}, {6, 2}, {2, 3});
    CHECK(detour && detour->cost == 12);
    CHECK(detour->pixels ==
          std::vector<Pixel>{{0, 2}, {0, 3}, {1, 3}, {2, 3}, {3, 3}, {4, 3}, {5, 3}, {6, 3}, {6, 2}});
    CHECK(route(alley, {0, 2}, {6, 2}, {4, 3})->cost == 15);
    CHECK(route(alley, {2, 2}, {2, 2})->pixels == std::vector<Pixel>{{2, 2}});
    CHECK(route(Board{"...#", "...."}, {0, 0}, {3, 1}, {2, 0})->cost == 6);
    CHECK(!route(Board{".#."}, {0, 0}, {2, 0}));
    CHECK(route(Board{".#", ".."}, {0, 0}, {1, 1}, {INT_MAX, INT_MAX})->cost == 4294967296LL);

    auto invalid = [](Grid map, Pixel p, Penalty fee = {}) {
        try {
            route(map, {0, 0}, p, fee);
            CHECK(false);
        } catch (const std::invalid_argument&) {
        }
    };
    invalid({}, {});
    invalid(Board{".", ".."}, {});
    invalid(alley, {2, 1});
    invalid(alley, {-1, 0});
    invalid(alley, {}, {1, -1});
    invalid(alley, {}, {-1, 1});

    for (int mask = 0; mask < 128; ++mask) {
        Board map(3, "...");
        for (unsigned i = 1; i <= 7; ++i)
            if (mask & (1 << (i - 1))) map[i / 3][i % 3] = '#';
        for (Penalty fee : {Penalty{0, 0}, {2, 0}, {0, 3}, {2, 3}, {7, 1}})
            compare(map, {0, 0}, {2, 2}, fee);
    }

    std::mt19937 random(971);
    for (int run = 0; run < 500; ++run) {
        Board map(10, std::string(12, '.'));
        for (auto& row : map)
            for (auto& c : row)
                if (random() % 4 == 0) c = '#';
        map[8][1] = map[1][10] = '.';
        compare(map, {1, 8}, {10, 1}, {run % 6, run % 7});
    }
}
