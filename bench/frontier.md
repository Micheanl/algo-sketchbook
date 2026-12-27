# Ordered update experiments

This page records the earlier two-pass version. See [run optimization](replay.md) for the new implementation, later frames and independent projects. The original `frontier_time` target still times the old solver for comparison.

[Chinese manuscript](../paper/ordered-updates.pdf) · [English manuscript](../paper/ordered-updates-en.pdf) · [Inputs and provenance](results/frames.md)

There are 18 constructed inputs and four sets of replayed UI changes. Each solver returns the same cost **and the same cuts** on every frame before timing starts. Only the amount of work differs. The data and implementation are pinned at [329d974](https://github.com/Micheanl/algo-sketchbook/tree/329d974ad243392caaa3cafa7386d228c35bd39b).

## What changed

`history` retains at most 2F + 1 starts after a row. `boundary` adds the option of starting immediately below that row. `frontier` also compares starts with the same horizontal span. Its theoretical count includes only the old starts remaining **after** each iteration. The new row's provisional start, vector capacity, output and predecessor arrays are separate.

On the four UI clips the cumulative counts fell from 51,750 to 30,218, a 41.6% drop. Each clip reached a peak of seven with `history` and four with `frontier`. Both implementations still keep a predecessor array. At F = 3 the extra pass and comparisons can outweigh the smaller list. The original entry point remains available.

## Reproduce from the repository root

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=g++
cmake --build build --parallel --target frontier_time frontier_heap frontier upload witness
ctest --test-dir build -R '^(frontier|upload|witness)$' --output-on-failure
python3 -m zipfile -e bench/results/frontier/rows.zip build/rows
build/frontier_time --counts build/rows/*.txt > states.csv
taskset -c 6 build/frontier_time build/rows/*.txt > time.csv
taskset -c 6 build/frontier_heap build/rows/*.txt > heap.csv
```

Use a different core if necessary. Repeat in a new build directory with `clang++`. [The archive](results/frontier/rows.zip) contains only row coordinates. The optional [extractor](extract_frames.py) can regenerate them from pinned upstream files. The command above needs no network. `--counts` runs a separate, untimed pass.

The [harness](frontier.cpp) compares a quadratic enumeration, ordinary PELT, PELT including empty rows, a comparison with the newest start, the full one-sided history, the boundary-only variant and the two-sided frontier. PELT uses K = 0. All pruning comparisons favor later starts at equal cost.

[Base inputs](frames.hpp) include a vertical bar, seeded dots, a diagonal, pulses, gaps, a high-fee diagonal and the one-sided tight family. The `blocks` cases repeat the tight construction for 4,096 rows. `descent` has widths 256 down to 1. In each [alternating input](stairs.hpp), F = 36m³ and n = m². These large fees test scaling and do not describe RFB header sizes.

## Median times in microseconds

The machine used Fedora 45 on an AMD Ryzen 9 7945HX. GCC 16.2.1 and Clang 23.1.6 shared libstdc++ 16 and used C++26 with `-O3 -DNDEBUG` and no LTO. Each [timing](time.cpp) is the median of 11 shuffled batch means after warmup and calibration to at least 4 ms. One call processes an entire case, including all nonempty pairs for a replay. Do not compare different-sized clips as per-frame timings. Input extraction and checking are outside the timer. No network or rendering time is included.

[Raw GCC times](results/frontier/gcc-time.csv) · [Raw Clang times](results/frontier/clang-time.csv) · [GCC peak bytes](results/frontier/gcc-heap.csv) · [Clang peak bytes](results/frontier/clang-heap.csv) · [State counts](results/frontier/states.csv)

### GCC

| Case | Full DP | PELT | Gap | Latest | History | Boundary | Frontier |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| bar | 7,865.98 | 35.22 | 34.72 | 34.65 | 34.87 | 61.11 | 59.43 |
| dots | 7,880.23 | 42.73 | 42.21 | 38.61 | 39.24 | 66.97 | 66.23 |
| diagonal | 7,944.34 | 42.15 | 41.50 | 40.33 | 44.29 | 70.44 | 71.18 |
| pulses | 7,926.53 | 42.88 | 41.73 | 40.16 | 42.01 | 68.75 | 68.44 |
| gaps | 7,892.10 | 15,889.87 | 38.59 | 38.62 | 39.26 | 69.35 | 68.38 |
| diagonal_fee | 7,971.65 | 252.31 | 239.54 | 229.93 | 264.92 | 332.60 | 362.21 |
| tight | 2,046.94 | 3,785.76 | 3,678.31 | 3,465.19 | 4,163.92 | 5,385.67 | 33.47 |
| blocks_3 | 7,963.34 | 49.05 | 48.04 | 47.55 | 51.23 | 76.54 | 68.70 |
| blocks_15 | 7,959.78 | 136.21 | 130.90 | 118.18 | 137.36 | 186.19 | 67.21 |
| blocks_63 | 7,976.40 | 481.23 | 468.47 | 433.67 | 520.34 | 673.80 | 66.95 |
| blocks_255 | 7,979.96 | 1,836.78 | 1,805.61 | 1,767.03 | 2,115.80 | 2,651.87 | 66.84 |
| blocks_1023 | 8,032.20 | 7,510.97 | 7,360.18 | 6,868.63 | 8,289.85 | 10,772.53 | 66.73 |
| descent | 32.70 | 58.03 | 57.05 | 53.50 | 64.65 | 84.06 | 96.45 |
| alternating_4 | 0.20 | 0.35 | 0.35 | 0.33 | 0.38 | 0.52 | 0.57 |
| alternating_8 | 2.15 | 4.00 | 3.91 | 3.61 | 4.34 | 6.32 | 7.19 |
| alternating_16 | 33.01 | 59.87 | 58.36 | 54.89 | 67.45 | 98.21 | 114.37 |
| alternating_32 | 504.76 | 944.36 | 922.69 | 867.63 | 1,050.78 | 1,556.28 | 1,804.13 |
| alternating_48 | 2,565.20 | 4,813.39 | 4,710.09 | 4,428.69 | 5,366.68 | 7,889.73 | 9,181.53 |
| launcher | 25.75 | 5.46 | 5.26 | 5.17 | 5.55 | 8.79 | 8.48 |
| sidebar | 1,575.87 | 83.32 | 81.33 | 75.99 | 79.75 | 130.35 | 127.67 |
| suggestions | 879.06 | 43.50 | 42.09 | 40.88 | 42.93 | 67.40 | 65.23 |
| terminal | 1,617.13 | 100.24 | 97.51 | 94.73 | 100.96 | 159.95 | 156.65 |

### Clang

| Case | Full DP | PELT | Gap | Latest | History | Boundary | Frontier |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| bar | 7,113.22 | 23.94 | 22.04 | 22.25 | 24.72 | 26.05 | 26.47 |
| dots | 7,043.17 | 30.49 | 28.41 | 19.35 | 20.22 | 30.17 | 30.74 |
| diagonal | 7,089.47 | 40.03 | 37.79 | 31.00 | 29.71 | 44.41 | 44.29 |
| pulses | 7,109.66 | 32.51 | 31.09 | 25.62 | 23.31 | 36.77 | 37.60 |
| gaps | 7,034.86 | 16,830.23 | 17.96 | 19.33 | 20.20 | 32.79 | 33.00 |
| diagonal_fee | 7,082.35 | 245.85 | 228.26 | 230.75 | 280.50 | 345.73 | 340.91 |
| tight | 1,899.11 | 3,799.42 | 3,504.37 | 3,631.41 | 4,654.28 | 5,555.46 | 22.02 |
| blocks_3 | 7,081.16 | 44.98 | 43.29 | 40.94 | 44.39 | 58.79 | 42.27 |
| blocks_15 | 7,018.23 | 126.45 | 117.28 | 115.62 | 143.59 | 182.25 | 43.21 |
| blocks_63 | 7,019.42 | 470.99 | 438.34 | 446.21 | 574.81 | 689.24 | 43.75 |
| blocks_255 | 7,084.73 | 1,829.36 | 1,683.32 | 1,722.20 | 2,237.50 | 2,679.18 | 43.32 |
| blocks_1023 | 7,228.39 | 7,486.04 | 6,925.62 | 7,132.22 | 9,156.59 | 10,977.94 | 43.34 |
| descent | 30.52 | 59.94 | 54.64 | 57.57 | 75.91 | 86.51 | 88.20 |
| alternating_4 | 0.19 | 0.34 | 0.31 | 0.32 | 0.38 | 0.52 | 0.53 |
| alternating_8 | 1.96 | 3.81 | 3.53 | 3.61 | 4.65 | 6.74 | 7.00 |
| alternating_16 | 28.57 | 59.14 | 54.77 | 55.04 | 71.74 | 105.23 | 108.94 |
| alternating_32 | 445.69 | 926.55 | 852.20 | 887.37 | 1,162.09 | 1,685.69 | 1,758.71 |
| alternating_48 | 2,235.72 | 4,765.89 | 4,413.26 | 4,565.24 | 5,886.72 | 8,629.42 | 9,005.80 |
| launcher | 23.57 | 4.36 | 4.10 | 3.94 | 4.33 | 5.07 | 4.45 |
| sidebar | 1,435.47 | 67.96 | 64.37 | 53.52 | 57.49 | 70.13 | 65.17 |
| suggestions | 794.32 | 34.43 | 32.94 | 30.09 | 32.47 | 37.58 | 33.04 |
| terminal | 1,461.29 | 76.58 | 72.30 | 66.12 | 71.70 | 83.71 | 78.38 |

## Variability and storage

Interquartile ranges use inclusive linear interpolation on the eleven per-call means. The [heap probe](heap.cpp) counts peak additional bytes requested by ordinary C++ allocation in a separate invocation. GCC and Clang reported the same byte counts. The trace reader, input vectors and stack space are excluded.

| Case | History IQR, GCC | Frontier IQR, GCC | History IQR, Clang | Frontier IQR, Clang | History bytes | Frontier bytes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| bar | 34.80 to 34.91 | 59.08 to 59.62 | 24.66 to 24.84 | 26.41 to 26.58 | 32,864 | 32,864 |
| dots | 39.14 to 39.38 | 66.18 to 66.61 | 20.21 to 20.32 | 30.66 to 30.78 | 81,984 | 82,048 |
| diagonal | 44.14 to 44.49 | 71.03 to 71.48 | 29.66 to 29.73 | 44.23 to 44.41 | 57,472 | 57,472 |
| pulses | 41.95 to 42.19 | 68.33 to 68.55 | 23.13 to 23.66 | 37.46 to 38.21 | 81,984 | 82,048 |
| gaps | 39.16 to 39.49 | 68.24 to 68.86 | 20.19 to 20.27 | 32.84 to 33.10 | 81,952 | 81,984 |
| diagonal_fee | 264.66 to 265.74 | 360.76 to 363.02 | 279.28 to 281.91 | 340.50 to 341.13 | 36,864 | 36,864 |
| tight | 4,146.11 to 4,181.14 | 33.31 to 33.62 | 4,645.97 to 4,664.97 | 21.93 to 22.09 | 114,688 | 16,576 |
| blocks_3 | 51.17 to 51.28 | 68.52 to 69.05 | 44.26 to 44.44 | 42.08 to 42.53 | 57,600 | 57,472 |
| blocks_15 | 137.21 to 137.73 | 67.10 to 67.36 | 143.20 to 144.09 | 43.13 to 43.25 | 39,936 | 39,040 |
| blocks_63 | 519.23 to 521.31 | 66.84 to 67.11 | 574.07 to 576.74 | 43.65 to 43.87 | 38,912 | 34,432 |
| blocks_255 | 2,106.30 to 2,121.74 | 66.75 to 66.94 | 2,234.53 to 2,241.66 | 43.21 to 43.43 | 57,344 | 33,280 |
| blocks_1023 | 8,267.29 to 8,311.22 | 66.54 to 66.78 | 9,153.03 to 9,174.40 | 43.26 to 43.49 | 131,072 | 32,992 |
| descent | 64.63 to 64.99 | 96.31 to 96.67 | 74.50 to 78.57 | 87.45 to 90.43 | 14,336 | 14,336 |
| alternating_4 | 0.38 to 0.38 | 0.57 to 0.58 | 0.38 to 0.38 | 0.53 to 0.54 | 896 | 896 |
| alternating_8 | 4.28 to 4.45 | 7.14 to 7.33 | 4.64 to 4.66 | 6.95 to 7.01 | 3,584 | 3,584 |
| alternating_16 | 66.04 to 67.75 | 113.39 to 114.90 | 71.49 to 71.93 | 108.58 to 109.59 | 14,336 | 14,336 |
| alternating_32 | 1,048.85 to 1,056.27 | 1,793.29 to 1,819.12 | 1,159.71 to 1,168.32 | 1,752.48 to 1,768.66 | 57,344 | 57,344 |
| alternating_48 | 5,357.18 to 5,384.49 | 9,109.69 to 9,276.51 | 5,877.82 to 5,914.03 | 8,977.31 to 9,021.83 | 215,040 | 215,040 |
| launcher | 5.54 to 5.57 | 8.44 to 8.49 | 4.31 to 4.35 | 4.43 to 4.49 | 1,840 | 1,680 |
| sidebar | 79.63 to 80.10 | 127.23 to 127.75 | 57.30 to 57.54 | 64.82 to 65.66 | 8,576 | 8,576 |
| suggestions | 42.80 to 43.06 | 64.99 to 65.45 | 32.46 to 32.58 | 32.93 to 33.09 | 11,224 | 11,096 |
| terminal | 99.96 to 101.52 | 156.06 to 157.25 | 71.19 to 71.84 | 78.08 to 78.57 | 8,528 | 8,528 |

## Modeled bytes

For a single 32-bit Raw message per nonempty frame, the byte count is four times the sum of the returned cost and frame count. This assumes the update fits in one message. The reference sends one bounding interval per changed row. Grouping saved 164,412 of 40,894,172 modeled bytes across these four clips. All seven solvers attain that same saving. The 41.6% change in candidate counts does not describe a bandwidth saving.
