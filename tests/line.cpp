#include "../bench/line.hpp"
#include "check.hpp"

#include <limits>
#include <vector>

using sketch::Pixel;

void check_line(Pixel a, Pixel b) {
    const auto expected = sketch::line(a, b);
    CHECK(baseline::bresenham(a, b) == expected);
    CHECK(baseline::branchless(a, b) == expected);
    CHECK(baseline::batch(a, b) == expected);
}

int main() {
    std::vector<Pixel> grid;
    for (int y = -4; y <= 4; ++y)
        for (int x = -4; x <= 4; ++x) grid.push_back({x, y});
    for (Pixel a : grid)
        for (Pixel b : grid) check_line(a, b);

    for (int length : {63, 64, 65, 65'534, 65'535, 65'536}) {
        for (int slope : {1, length / 2, length - 1}) {
            for (int dx : {-length, length}) {
                for (int dy : {-slope, slope}) {
                    check_line({0, 0}, {dx, dy});
                    check_line({0, 0}, {dy, dx});
                }
            }
        }
    }

    constexpr int low = std::numeric_limits<int>::min();
    constexpr int high = std::numeric_limits<int>::max();
    check_line({low, high}, {low + 100, high - 83});
    check_line({high, low}, {high - 41, low + 97});
}
