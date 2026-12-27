#include <sketch/profile.hpp>
#include "../bench/profile.hpp"
#include "check.hpp"

#include <climits>
#include <random>

using Indices = std::vector<std::size_t>;

void check_profile(std::span<const int> samples, int tolerance) {
    auto result = sketch::simplify(samples, tolerance);
    CHECK(result == baseline::simplify(samples, tolerance));
    if (samples.empty()) return;
    CHECK(result.front() == 0 && result.back() + 1 == samples.size());
    for (std::size_t i = 1; i < result.size(); ++i) {
        CHECK(result[i - 1] < result[i]);
        CHECK(baseline::fits(samples, result[i - 1], result[i], tolerance));
    }
    if (tolerance < INT_MAX) CHECK(sketch::simplify(samples, tolerance + 1).size() <= result.size());
}

void enumerate(std::vector<int>& samples) {
    for (int t : {0, 1, 2}) check_profile(samples, t);
    if (samples.size() == 8) return;
    for (int value : {-2, 0, 1}) {
        samples.push_back(value);
        enumerate(samples);
        samples.pop_back();
    }
}

int main() {
    const int dip[]{0, 1, -1, 0};
    CHECK(sketch::simplify(dip, 1) == Indices{0, 3});
    const int limits[]{INT_MIN, INT_MAX, INT_MIN, INT_MAX};
    check_profile(limits, INT_MAX);
    CHECK(sketch::simplify(limits, INT_MAX) == Indices{0, 1, 2, 3});
    CHECK(sketch::simplify({}, 0).empty());
    try {
        sketch::simplify(dip, -1);
        CHECK(false);
    } catch (const std::invalid_argument&) {
    }

    std::vector<int> values;
    enumerate(values);
    std::mt19937 random(17);
    std::uniform_int_distribution<int> sample(-100, 100);
    values.resize(50);
    for (int i = 0; i < 1000; ++i) {
        for (int& v : values) v = sample(random);
        check_profile(values, i % 101);
    }
}
