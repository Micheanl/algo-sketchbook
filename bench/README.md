# Benchmark notes

[Reversals and whole-frame updates](turn.md) · [Changing spans and Clang](dispatch.md)

[Graphics benchmarks](graphics.md) · [Ordered rectangle updates](frontier.md) · [Run optimization](replay.md)

A route across an open 160 × 160 grid takes about 19 µs with A* and 7.36 ms with four-direction Dijkstra on GCC. Put walls on roughly one in five cells and the ratio drops from 381× to 1.78×. A straight shot to the goal is a particularly favorable case for the heuristic.

## Results

Each entry is the median time per invocation in microseconds. The ratio divides the reference median by the library median. Each row uses the same input for both methods. The five rows above 100× on both compilers are the long LIS, the thin triangle, both profiles and the open grid.

| Input | Reference → library | GCC µs | Ratio | Clang µs | Ratio |
| --- | --- | ---: | ---: | ---: | ---: |
| `search_short` | naive → kmp | 333.19 → 99.48 | 3.35× | 283.99 → 95.00 | 2.99× |
| `search_repeated` | naive → kmp | 16,699.65 → 365.03 | 45.75× | 16,791.07 → 177.13 | 94.79× |
| `lis_32` | quadratic → tails | 0.299 → 0.106 | 2.81× | 0.254 → 0.096 | 2.65× |
| `lis_8192` | quadratic → tails | 40,674.00 → 52.49 | 774.85× | 42,633.08 → 112.78 | 378.03× |
| `edit_1024` | matrix → row | 3,875.41 → 1,021.69 | 3.79× | 4,156.81 → 1,022.58 | 4.07× |
| `line_16` | interpolate → dda | 0.048 → 0.016 | 3.07× | 0.041 → 0.018 | 2.33× |
| `line_4096` | interpolate → dda | 11.18 → 1.936 | 5.78× | 9.654 → 2.349 | 4.11× |
| `triangle_wide` | edge → scan | 247.82 → 42.09 | 5.89× | 365.17 → 117.51 | 3.11× |
| `triangle_thin` | edge → scan | 2,005.98 → 6.010 | 333.79× | 2,675.62 → 7.466 | 358.38× |
| `clip_4096` | cohen → liang | 50.92 → 38.25 | 1.33× | 61.60 → 47.99 | 1.28× |
| `cubic_s` | uniform → adaptive | 2.489 → 2.017 | 1.23× | 2.226 → 1.600 | 1.39× |
| `cubic_straight` | uniform → adaptive | 1.791 → 0.023 | 77.16× | 1.426 → 0.022 | 63.87× |
| `profile_noise` | rescan → slope | 2,248.78 → 11.23 | 200.32× | 2,730.24 → 23.49 | 116.25× |
| `profile_ramp` | rescan → slope | 1,439.03 → 6.421 | 224.10× | 1,432.20 → 7.908 | 181.11× |
| `route_open` | dijkstra4 → astar2 | 7,363.76 → 19.33 | 380.93× | 9,719.40 → 23.36 | 416.13× |
| `route_walls` | dijkstra4 → astar2 | 4,763.52 → 2,673.84 | 1.78× | 5,741.88 → 2,952.86 | 1.94× |

## What changed

- **Drawing lines.** Five methods produce the same pixels, including the half-step ties. Integer DDA had the lowest median for the long line on both compilers. Removing the branch did not improve that case. The fixed-point version falls back to DDA above 65,535 steps.
- **Curves.** The initial adaptive S curve took 7.48 µs on GCC. Computing midpoints directly within the checked range and using a square root for ordinary chord lengths brought it down to 2.02 µs. Both methods satisfy the same error test. They can emit different numbers of points. The straight test has unevenly spaced collinear controls, so its parameter speed varies even though the geometry is straight.
- **Clipping.** A shorter version sent every non-axis-aligned segment through the narrow-window intersection code. It passed the clipping tests but took 106.47 µs for the batch, compared with 38.20 µs before that change. The general case keeps the parameter interval fast path.
- **Grid routing.** Comparing `dijkstra4` to `dijkstra2` isolates the effect of merging opposite headings. Comparing `dijkstra2` to `astar2` then isolates the search heuristic. They share the grid and queue code.
- **Storage.** Edit distance needs 8,200 peak heap bytes for a single row versus 8,437,800 for the matrix. KMP spends extra space on its prefix table. An input with no matches can leave the direct search at zero allocated bytes.
- **Code size.** The first complete version (commit `5a99b20`) had 454 nonblank, non-comment lines in `include/sketch/*.hpp`. The measured revision (`daacb0e`) has 453 under the same formatting. Halving the implementation would require 227. The reference programs, tests and results are outside this count.

## Full measurements

Brackets give the 25th and 75th percentiles in µs, using linear interpolation across eleven per-batch means. The heap measurements agreed across compilers.

| Input | Method | GCC median [Q1, Q3] | Clang median [Q1, Q3] | Peak bytes |
| --- | --- | ---: | ---: | ---: |
| `search_short` | naive | 333.19 [310.00, 334.82] | 283.99 [282.99, 284.36] | 8 |
| `search_short` | kmp | 99.48 [98.93, 102.54] | 95.00 [94.96, 101.33] | 72 |
| `search_repeated` | naive | 16,699.65 [16,613.57, 16,785.13] | 16,791.07 [16,598.13, 16,835.60] | 0 |
| `search_repeated` | kmp | 365.03 [364.40, 366.40] | 177.13 [176.15, 177.91] | 131,072 |
| `lis_32` | quadratic | 0.299 [0.290, 0.302] | 0.254 [0.251, 0.275] | 608 |
| `lis_32` | tails | 0.106 [0.105, 0.107] | 0.096 [0.094, 0.097] | 352 |
| `lis_8192` | quadratic | 40,674.00 [40,511.93, 41,055.13] | 42,633.08 [42,422.33, 42,804.65] | 134,144 |
| `lis_8192` | tails | 52.49 [52.23, 55.49] | 112.78 [105.10, 113.21] | 68,608 |
| `edit_1024` | matrix | 3,875.41 [3,802.09, 3,968.32] | 4,156.81 [4,035.70, 4,238.14] | 8,437,800 |
| `edit_1024` | row | 1,021.69 [1,018.87, 1,022.73] | 1,022.58 [1,021.99, 1,023.77] | 8,200 |
| `line_16` | interpolate | 0.048 [0.047, 0.048] | 0.041 [0.041, 0.041] | 136 |
| `line_16` | bresenham | 0.023 [0.023, 0.023] | 0.028 [0.028, 0.028] | 136 |
| `line_16` | dda | 0.016 [0.015, 0.016] | 0.018 [0.017, 0.018] | 136 |
| `line_16` | branchless | 0.021 [0.021, 0.022] | 0.018 [0.018, 0.018] | 136 |
| `line_16` | fixed | 0.022 [0.022, 0.022] | 0.029 [0.029, 0.029] | 136 |
| `line_4096` | interpolate | 11.18 [11.15, 11.21] | 9.654 [9.635, 9.664] | 32,776 |
| `line_4096` | bresenham | 3.696 [3.692, 3.720] | 4.745 [4.727, 4.757] | 32,776 |
| `line_4096` | dda | 1.936 [1.930, 1.941] | 2.349 [2.342, 2.377] | 32,776 |
| `line_4096` | branchless | 3.698 [3.690, 3.707] | 2.656 [2.653, 2.685] | 32,776 |
| `line_4096` | fixed | 3.307 [3.297, 3.313] | 5.445 [5.411, 5.476] | 32,776 |
| `triangle_wide` | edge | 247.82 [245.16, 249.89] | 365.17 [363.58, 368.96] | 1,500,344 |
| `triangle_wide` | scan | 42.09 [41.87, 42.58] | 117.51 [115.37, 118.34] | 1,500,344 |
| `triangle_thin` | edge | 2,005.98 [1,995.59, 2,062.37] | 2,675.62 [2,604.98, 2,736.18] | 49,152 |
| `triangle_thin` | scan | 6.010 [6.001, 6.026] | 7.466 [7.390, 7.565] | 49,152 |
| `clip_4096` | cohen | 50.92 [50.72, 51.09] | 61.60 [61.00, 62.23] | 0 |
| `clip_4096` | liang | 38.25 [38.21, 38.58] | 47.99 [47.58, 48.68] | 0 |
| `cubic_s` | uniform | 2.489 [2.474, 2.498] | 2.226 [2.218, 2.264] | 4,112 |
| `cubic_s` | adaptive | 2.017 [2.007, 2.027] | 1.600 [1.591, 1.605] | 3,072 |
| `cubic_straight` | uniform | 1.791 [1.787, 1.797] | 1.426 [1.418, 1.590] | 2,064 |
| `cubic_straight` | adaptive | 0.023 [0.023, 0.023] | 0.022 [0.022, 0.024] | 48 |
| `profile_noise` | rescan | 2,248.78 [2,244.92, 2,258.88] | 2,730.24 [2,640.30, 2,820.18] | 57,344 |
| `profile_noise` | slope | 11.23 [11.19, 11.23] | 23.49 [23.06, 23.90] | 57,344 |
| `profile_ramp` | rescan | 1,439.03 [1,430.87, 1,451.94] | 1,432.20 [1,418.25, 1,444.08] | 32,792 |
| `profile_ramp` | slope | 6.421 [6.360, 6.427] | 7.908 [7.836, 8.039] | 32,792 |
| `route_open` | dijkstra4 | 7,363.76 [7,340.60, 7,392.84] | 9,719.40 [9,610.76, 9,791.23] | 1,302,536 |
| `route_open` | dijkstra2 | 3,843.35 [3,839.20, 3,876.00] | 5,189.77 [5,168.99, 5,255.67] | 651,272 |
| `route_open` | astar2 | 19.33 [19.29, 19.41] | 23.36 [23.17, 23.77] | 632,840 |
| `route_walls` | dijkstra4 | 4,763.52 [4,727.91, 4,794.99] | 5,741.88 [5,727.63, 5,776.90] | 1,265,672 |
| `route_walls` | dijkstra2 | 3,085.84 [3,077.53, 3,099.50] | 3,746.59 [3,738.28, 3,756.68] | 632,840 |
| `route_walls` | astar2 | 2,673.84 [2,671.17, 2,702.04] | 2,952.86 [2,936.54, 2,963.85] | 651,272 |

## Reproduce

Recorded on an AMD Ryzen 9 7945HX, Fedora 45 x86-64, GCC 16.2.1 and Clang 23.1.6 with libstdc++ 16. Each build used C++26, `-O3 -DNDEBUG`, no LTO and no native architecture flags. CPU frequency scaling stayed enabled. The single benchmark thread ran on logical CPU 6.

From the repository root, choose an available core or omit `taskset -c 6` on other systems.

```sh
cmake -S . -B build -DCMAKE_CXX_COMPILER=g++ -DCMAKE_BUILD_TYPE=Release
cmake --build build --target bench_time bench_heap --parallel
taskset -c 6 build/bench_time > time.csv
taskset -c 6 build/bench_heap > heap.csv
```

Use a fresh build directory and `-DCMAKE_CXX_COMPILER=clang++` for Clang. The [inputs](run.cpp) use a fixed seed of 42. Each method warms up, doubles its batch size until a batch takes at least 4 ms, then runs eleven measured rounds in shuffled order. The [timer](time.cpp) uses a steady clock. Divide `total_ns` by `calls` for nanoseconds per invocation. Throughput in calls per second is `calls × 10⁹ / total_ns`.

Input construction and validation happen outside the timer. Each call includes output construction and destruction. The clipping case processes 4,096 segments per invocation. A separate translation unit consumes each result so the compiler cannot discard it. Very short calls include dispatch overhead. These are repeated runs on the same data, so cache and branch history matter.

The [heap probe](heap.cpp) runs separately. It counts the maximum live bytes requested through ordinary C++ `operator new` above the pre-call level. That includes the return value and temporary buffers, excludes caller-owned inputs, stack space, allocator metadata and unrelated process memory.

## Inputs and raw data

- Two 131,072-byte searches use an eight-byte substring and a 16,384-byte pattern ending in a mismatch after repeated `a` bytes. LIS sees 32 or 8,192 seeded integers. Edit distance compares two 1,024-byte strings.
- The line lengths count steps, so the outputs contain 17 and 4,097 pixels. The thin triangle spans 2,048 × 2,048 cells. Most of that box is empty. Both cubics use tolerance 0.1.
- Both profiles have 2,048 samples at tolerance four. One contains noise. The other is a ramp with jitter small enough to fit one segment. Both favor early termination for different reasons.
- Both maps use opposite corners, a turn fee of two and a wall fee of three. The random map keeps its left edge and bottom row open to guarantee a route.

[GCC times](results/gcc-time.csv) · [Clang times](results/clang-time.csv) · [GCC heap](results/gcc-heap.csv) · [Clang heap](results/clang-heap.csv) · [Earlier trials](results/trials.csv)
