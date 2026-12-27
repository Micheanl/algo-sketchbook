#include "measure.hpp"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <numeric>
#include <random>
#include <string>
#include <vector>

void observe(const void*) {}

static auto batch(const Trial& trial, int repetitions) {
    using namespace std::chrono;
    const auto start = steady_clock::now();
    for (int i = 0; i < repetitions; ++i) trial.run();
    return duration_cast<nanoseconds>(steady_clock::now() - start);
}

void measure(std::string_view input, std::initializer_list<Trial> trials) {
    std::vector<int> counts(trials.size(), 1);
    std::vector<std::size_t> order(trials.size());
    std::iota(order.begin(), order.end(), 0);
    for (auto i : order) {
        const auto& trial = trials.begin()[i];
        trial.run();
        while (batch(trial, counts[i]) < std::chrono::milliseconds(4)) counts[i] *= 2;
    }

    // 轮流跑，免得同一个版本老是碰上刚开始那几秒的高频。
    const auto seed = std::getenv("SKETCH_SEED");
    std::mt19937 random(seed ? static_cast<unsigned>(std::stoul(seed)) : 981u);
    for (int round = 1; round <= 11; ++round) {
        std::ranges::shuffle(order, random);
        for (auto i : order) {
            const auto& trial = trials.begin()[i];
            const auto elapsed = batch(trial, counts[i]);
            std::cout << input << ',' << trial.name << ',' << round << ',' << counts[i] << ','
                      << elapsed.count() << '\n';
        }
    }
}

void header() { std::cout << "input,method,round,calls,total_ns\n"; }
