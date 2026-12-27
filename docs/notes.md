# What the tests check

## Graphics exercises

- [Convex hulls, diameter and point queries](hull.md)
- [Ray intersections and mesh traversal](rays.md)
- [Distance fields and brush placement](distance.md)
- [Box blur and crop scoring](image.md)
- [Bright ridge tracking](ridge.md)
- [Grouping changed rows](upload.md)

## When does a detour pay off?

[Grid routing](../include/sketch/route.hpp) allows four moves. A `#` blocks the cell. All other characters are walkable. An orthogonal neighbor of a wall counts as shaded, even if it touches several walls. The outside of the map is empty for this calculation.

Each move costs one. Add the turn penalty on a direction change and the wall penalty on entering a shaded cell. The first step has no turn charge. The start costs nothing and the goal is charged like any other destination.

The [example](#try-a-route) has a straight route of cost `6 + 3w` and a detour of cost `8 + 2t`. With a turn penalty of 2, the detour wins as soon as the wall penalty exceeds 2. Raise the turn penalty to 4 while keeping the wall penalty at 3 and the straight line wins again, 15 to 16.

### Why two states per cell suffice

A single best cost per cell loses information. Consider this map with no wall penalty and a turn penalty of 2.

```text
S..#
...G
```

Both right–right–down and down–right–right reach the cell just left of G at cost 5. Only the second path can finish without turning. A tie broken in favor of the first path can give 8 instead of 6.

The implementation records the incoming **axis**. The only direction change it fails to charge is an immediate reversal. Delete the two steps of any such reversal. This strictly reduces step cost, removes nonnegative wall charges and cannot increase the number of axis changes. The last claim follows because replacing a sequence of axes with its endpoints cannot add a change. Thus no cheapest axis path reverses. Its score is also correct under the full four-direction rule.

A* estimates the remaining cost with Manhattan distance plus one turn whenever the other axis still needs movement. Every completion must pay both terms. Taking a step decreases Manhattan distance by at most one, and the extra turn can disappear only on a change of axis. This gives a consistent lower bound. The first goal removed from the queue at its current best cost is optimal.

[The tests](../tests/route.cpp) enumerate all simple paths on each of the 128 possible 3×3 maps with opposite corners fixed open, at five pairs of penalties. Removing a loop always saves steps and cannot add direction changes, so these paths suffice. There are also 500 seeded larger maps checked against Dijkstra. All three searches share neighbor generation. The small exhaustive check computes its own neighbors and scores independently.

A blocked or out-of-range endpoint, a negative penalty, a ragged or empty grid, or more than 500 million cells raises `std::invalid_argument`. A valid map without a path returns `std::nullopt`. Equal-cost paths need not have the same shape.

## Can we stop at the first bad endpoint?

[Profile simplification](../include/sketch/profile.hpp) treats sample `i` as the point `(i, y[i])`. Keep both endpoints and choose the fewest straight segments with vertical error at most `e` at every sample.

Take heights `[0, 1, -1, 0]` and error 1. From index 0, the line to index 2 misses the second sample by 1.5. The line to index 3 is flat and fits every sample. Stopping as soon as one endpoint fails would lose the best answer.

For a fixed start `i`, a sample `k > i` allows exactly the slopes in the closed interval

```text
(y[k] - y[i] - e) / (k - i)  ≤  slope  ≤  (y[k] - y[i] + e) / (k - i)
```

Before testing endpoint `j`, the running interval is the intersection for all samples strictly between `i` and `j`. A segment fits exactly when its slope belongs to this intersection. Then intersect with the interval for `j`. An empty intersection can never grow back. That is when the scan can stop.

Each valid pair gives a forward edge of cost one. Processing vertices in index order gives the shortest path to every vertex needed for the final result. Once a path to the last sample is known, a start that already needs at least that many edges after one more move cannot improve it. Equal scores keep the earlier predecessor.

The comparisons use integer cross products. With 32-bit samples, a nonnegative 32-bit signed tolerance and at most one billion samples, each product is below 6.45 × 10¹⁸ in magnitude. This fits a signed 64-bit integer. An invalid size or tolerance raises `std::invalid_argument`.

[The tests](../tests/profile.cpp) check every sequence of up to eight values over `{-2, 0, 1}` at three tolerances, then 1,000 longer inputs. The reference implementation checks every intermediate height directly. Increasing the tolerance must never require more samples because every previously valid edge is still valid.

## Sequences

- **KMP** keeps the longest prefix that is also a suffix of the text scanned so far. After a match the longest proper border survives. Resetting to zero would lose the second match of `aa` in `aaa`. The empty pattern matches at every byte boundary.
- **Strict LIS** keeps the smallest possible tail for each length. Replacing the first tail greater than or equal to the new value preserves all shorter choices. Extending a smaller tail gives a valid predecessor. Equal values replace each other without extending the sequence.
- **Edit distance** uses one row for the shorter string. Just before a cell is overwritten, its old value is the cost above it. The separate diagonal value belongs to the previous row and column. Both string algorithms operate on bytes, including embedded zeroes.

[The sequence tests](../tests/sequence.cpp) cover 3,969 pairs of binary strings and 3,280 sequences over three integers. They compare complete matches, reconstructed indices and edit counts against direct solutions.

## Geometry

- **Lines** traverse the longer axis one pixel at a time. The accumulated remainder decides when the other coordinate moves. The half-step bias depends on traversal direction so swapping endpoints reverses the pixel list exactly. [Five approaches](../bench/run.cpp) are compared across octants and near the fixed-point cutoff.
- **Triangles** use increasing y downward. At row `y`, intersect the edges at `y + 0.5`. For intersections L and R, integer columns run from `ceil(L - 0.5)` up to, but excluding, `ceil(R - 0.5)`. This assigns a shared edge to one triangle. Zero-area inputs return no pixels. Either span above 2³⁰ raises `std::out_of_range`. [Tests](../tests/raster.cpp) compare 15,625 ordered triples against direct edge tests.
- **Clipping** intersects the valid parameter intervals for four closed half-planes and preserves endpoint order. An empty interval means no intersection. Across a line from −10¹⁶ to 10¹⁶ the two parameters for a tiny window can both round to 0.5. Axis-aligned lines clamp directly. Very narrow intersections use the window boundaries to recover coordinates.
- **Cubic Béziers** split at the midpoint until both inner controls lie within tolerance of the finite chord. The region within that distance of a segment is convex. It contains the controls and therefore the curve in exact arithmetic. Distance to the infinite line would miss collinear curves that double back.

[Curve tests](../tests/curves.cpp) compare 9,604 segment/box combinations and sample seven cubics at 513 positions each for four tolerances and two methods. Regression cases cover huge horizontal, vertical and diagonal spans, plus tiny values whose products underflow. Clipping and subdivision use double precision. Near tangencies and extreme scale differences remain subject to roundoff. Coordinates must be finite with magnitude at most 10¹⁵⁰. An inverted box or invalid input raises `std::invalid_argument`. Tolerance must be finite and positive. Subdivision raises `std::length_error` if depth 20 is insufficient.

## Testing the tests

On Linux, run `python3 tests/mutate.py` from the repository root. It compiles temporary copies, verifies the original tests, then makes one change at a time. A failed build or timeout does not count as detection. Each changed program must fail a test assertion.

The first pass missed a removed height check because only triangle width was tested. The suite now checks both axes at and beyond the limit. All 59 selected changes trigger an assertion. That result applies to this particular set of changes.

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

From the project root, use CMake 3.30 or newer and a C++26 toolchain. The tests use `std::inplace_vector`. The recorded runs used GCC 16 and Clang 23 with libstdc++ 16.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The library is header-only. Add `include/` to the compiler's search path or link the CMake target `sketch`. The benchmarks are separate targets.

Run `python3 tests/snippets.py` to syntax-check each C++ example independently. Set `CXX` to select a compiler.
