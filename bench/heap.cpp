#include "measure.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <new>
#include <stdexcept>

struct alignas(std::max_align_t) Block {
    std::size_t bytes;
};

static std::size_t live, peak;

void* operator new(std::size_t bytes) {
    if (bytes > std::numeric_limits<std::size_t>::max() - sizeof(Block)) throw std::bad_alloc();
    auto* block = static_cast<Block*>(std::malloc(sizeof(Block) + bytes));
    if (!block) throw std::bad_alloc();
    block->bytes = bytes;
    live += bytes;
    peak = std::max(peak, live);
    return block + 1;
}

void operator delete(void* p) noexcept {
    if (!p) return;
    auto* block = static_cast<Block*>(p) - 1;
    live -= block->bytes;
    std::free(block);
}

void operator delete(void* p, std::size_t) noexcept { ::operator delete(p); }

void observe(const void*) {}

void measure(std::string_view input, std::initializer_list<Trial> trials) {
    for (const auto& trial : trials) {
        trial.run();
        const auto before = live;
        peak = live;
        trial.run();
        const auto extra = peak - before;
        if (live != before) throw std::runtime_error("live allocation after trial");
        std::cout << input << ',' << trial.name << ',' << extra << '\n';
    }
}

void header() { std::cout << "input,method,peak_bytes\n"; }
