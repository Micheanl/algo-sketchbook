![A straight route past three walls and a longer route that stays clear of them](docs/routing.svg)

# Algorithm Sketchbook

A collection of C++26 algorithms for sequences, raster graphics and grid routing. Each implementation has a small test program and a second approach to compare it with.

The two grids show the same trip. On the left, six steps take the shortest path. On the right, entering a gray cell next to a wall costs three extra. Going straight now costs 15. The detour costs 12, including two turns at two units each.

## Two experiments

- [Grid routing](include/sketch/route.hpp) keeps track of how a path entered each cell. Can two directions of travel share one state without changing the cheapest route?
- [Profile simplification](include/sketch/profile.hpp) keeps the fewest samples needed to draw a line within a given vertical error. When a candidate endpoint fails, can we stop looking?

[Proofs and counterexamples](docs/notes.md) · [Timings and heap usage](bench/README.md)

## Algorithms

| Implementation | What it returns | Time |
| --- | --- | --- |
| [KMP](include/sketch/sequence.hpp) | All matches, including overlaps | O(n + m) |
| [Longest increasing subsequence](include/sketch/sequence.hpp) | Indices of one strictly increasing subsequence of maximum length | O(n log n) |
| [Levenshtein distance](include/sketch/sequence.hpp) | Minimum number of single-byte edits | O(nm) |
| [Integer DDA](include/sketch/raster.hpp) | Pixels along a line, including both endpoints | O(pixels) |
| [Scanline rasterization](include/sketch/raster.hpp) | Covered pixels in row order | O(height + pixels) |
| [Liang–Barsky clipping](include/sketch/curves.hpp) | The part of a segment inside a closed rectangle | O(1) |
| [Cubic Bézier subdivision](include/sketch/curves.hpp) | A polyline at the requested tolerance | O(output points) |
| [Turn-aware A*](include/sketch/route.hpp) | A minimum-cost path and its score | O(cells log cells) |
| [Slope intervals](include/sketch/profile.hpp) | Indices of the retained samples | O(n²) worst case |

## Try a route

```cpp
#include <sketch/route.hpp>

int main() {
    const std::string map[]{".......", "..###..", ".......", ".......", "......."};
    auto path = sketch::route(map, {0, 2}, {6, 2}, {.turn = 2, .wall = 3});
    return path && path->cost == 12 ? 0 : 1;
}
```

## Build and test

Use CMake 3.30 or newer and a C++26 toolchain. The tests use `std::inplace_vector`. The recorded runs used GCC 16 and Clang 23 with libstdc++ 16.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The library is header-only. Add `include/` to the compiler's search path or link the CMake target `sketch`. The benchmarks are separate targets.
