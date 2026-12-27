#include <sketch/distance.hpp>
#include "../bench/distance.hpp"
#include "check.hpp"

#include <climits>
#include <cstdint>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

using namespace sketch;
using Mask = std::vector<std::string>;
using Field = std::vector<std::int64_t>;

void check_distances() {
    CHECK(squared_distances(Mask{"#..", "...", "..."}) == Field{0, 1, 4, 1, 2, 5, 4, 5, 8});
    CHECK(squared_distances(Mask{"#", ".", ".", "#"}) == Field{0, 1, 1, 0});
    CHECK(squared_distances(Mask{"#..", "..#", "#.."}) == Field{0, 1, 1, 1, 1, 0, 0, 1, 1});
    CHECK(squared_distances(Mask{"..", ".."}) == Field(4, no_blocker));
    CHECK(squared_distances(Mask{"##", "##"}) == Field(4, 0));
    Mask wide{std::string(70'001, '.')};
    wide.front().back() = '#';
    CHECK(squared_distances(wide).front() == 4'900'000'000LL);
    Mask tall(70'001, ".");
    tall.back() = "#";
    CHECK(squared_distances(tall).front() == 4'900'000'000LL);
}

void check_stamps() {
    Mask mask(5, ".....");
    CHECK(place_stamp(mask, {2, 2}, {3, 3}, {4, 4}) == Stamp{{2, 2}, 9});
    CHECK(place_stamp(mask, {0, 0}, {5, 5}, {0, 0}) == Stamp{{2, 2}, 9});
    mask[2][2] = '#';
    CHECK(place_stamp(mask, {0, 0}, {5, 5}, {2, 2}) == Stamp{{1, 1}, 2});
    CHECK(place_stamp(mask, {0, 0}, {5, 5}, {3, 3}) == Stamp{{3, 3}, 2});
    CHECK(place_stamp(mask, {1, 1}, {2, 2}, {0, 0}) == Stamp{{1, 1}, 2});
    CHECK(!place_stamp(mask, {2, 2}, {3, 3}, {}));
    CHECK(!place_stamp(mask, {1, 2}, {1, 4}, {}));
    CHECK(!place_stamp(mask, {0, 5}, {5, 5}, {}));
    CHECK(place_stamp(Mask{".."}, {}, {2, 1}, {INT_MIN, -INT_MAX}) == Stamp{{0, 0}, 1});
}

void exhaust_small_masks() {
    for (unsigned bits = 0; bits < 512; ++bits) {
        Mask mask(3, "...");
        for (unsigned i = 0; i < 9; ++i)
            if (bits & (1U << i)) mask[i / 3][i % 3] = '#';
        CHECK(squared_distances(mask) == baseline::squared_distances(mask));
        for (int y = 0; y < 3; ++y)
            for (int x = 0; x < 3; ++x)
                for (int bottom = y + 1; bottom <= 3; ++bottom)
                    for (int right = x + 1; right <= 3; ++right)
                        for (Pixel anchor : {Pixel{1, 1}, {3, -1}, {INT_MIN, INT_MAX}}) {
                            const Pixel a{x, y}, b{right, bottom};
                            CHECK(place_stamp(mask, a, b, anchor) ==
                                  baseline::place_stamp(mask, a, b, anchor));
                        }
    }
}

void check_rectangles() {
    std::mt19937 rng(916);
    for (unsigned i = 0; i < 200; ++i) {
        const auto width = 1U + rng() % 24, height = 1U + rng() % 20;
        Mask mask(height, std::string(width, '.'));
        Mask transposed(width, std::string(height, '.'));
        for (unsigned y = 0; y < height; ++y)
            for (unsigned x = 0; x < width; ++x)
                if (rng() % (i % 20 + 2) == 0) mask[y][x] = transposed[x][y] = '#';
        const auto d = squared_distances(mask), t = squared_distances(transposed);
        CHECK(d == baseline::squared_distances(mask));
        for (unsigned y = 0; y < height; ++y)
            for (unsigned x = 0; x < width; ++x) CHECK(d[y * width + x] == t[x * height + y]);
        const Pixel end{static_cast<int>(width), static_cast<int>(height)};
        const Pixel anchor{end.x / 2, end.y / 2};
        CHECK(place_stamp(mask, {}, end, anchor) == baseline::place_stamp(mask, {}, end, anchor));
    }
}

void check_invalid() {
    auto rejects = [](auto call) {
        try {
            call();
            CHECK(false);
        } catch (const std::invalid_argument&) {
        }
    };
    rejects([] { squared_distances({}); });
    rejects([] { squared_distances(Mask{""}); });
    rejects([] { squared_distances(Mask{".", ".."}); });
    rejects([] { place_stamp({}, {}, {}, {}); });
    const Mask mask{"...", "..."};
    rejects([&] { place_stamp(mask, {-1, 0}, {1, 1}, {}); });
    rejects([&] { place_stamp(mask, {0, -1}, {1, 1}, {}); });
    rejects([&] { place_stamp(mask, {2, 0}, {1, 1}, {}); });
    rejects([&] { place_stamp(mask, {0, 2}, {1, 1}, {}); });
    rejects([&] { place_stamp(mask, {}, {4, 2}, {}); });
    rejects([&] { place_stamp(mask, {}, {3, 3}, {}); });
}

}

int main() {
    check_distances();
    check_stamps();
    exhaust_small_masks();
    check_rectangles();
    check_invalid();
}
