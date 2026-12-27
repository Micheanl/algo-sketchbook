# Graphics benchmarks

These runs use the code in [7721f77](https://github.com/Micheanl/algo-sketchbook/tree/7721f77). The 29 inputs cover 12 routines. The table below compares the first and last method in each group. For the complete measurements, including intermediate methods, see [all trials](#all-trials).

## What mattered

- **Hull size.** Jarvis wins on the cloud with few exterior points. Sorting once wins on the chain where every point lies on the hull. The diameter and containment timings start with the hull already built.
- **Index reuse.** One ray does not pay for building the tree. A batch of 512 hits does. The `mesh_miss` input deliberately misses the root bounding box every time. It is a best case for early rejection.
- **Window size.** A rolling column sum beat the integral table on both blur sizes and used less memory. The crop routine uses the table because each score needs two rectangle sums. A direct scan beats the ridge queues at radius two.
- **Update planning.** The width rule and four other solvers return exactly the same partitions. On the gapped input a gap-aware PELT variant also keeps only one start. On the constructed worst case the quadratic reference is faster. See [candidate counts](results/graphics/upload-stats.csv) and the [paper](../paper/ordered-updates.pdf).

## Median speed ratios

Each ratio is the reference median divided by the library median for that row. Values below one favor the reference. Reusing a BVH excludes construction. The full table also reports building and querying a new tree.

| Input | Reference | Library | GCC | Clang |
| --- | --- | --- | ---: | ---: |
| `hull_cloud` | jarvis | andrew | 0.47× | 0.83× |
| `diameter_cloud` | pairs | calipers | 1.40× | 1.55× |
| `contains_cloud` | edges | fan | 1.97× | 3.61× |
| `hull_chain` | jarvis | andrew | 33.37× | 46.88× |
| `diameter_chain` | pairs | calipers | 56.19× | 46.58× |
| `contains_chain` | edges | fan | 33.76× | 78.72× |
| `ray_box` | faces | slabs | 1.56× | 1.18× |
| `ray_triangle` | plane | moller | 1.33× | 1.29× |
| `mesh_one` | linear | bvh | 131.39× | 78.98× |
| `mesh_batch` | linear | bvh | 130.07× | 75.37× |
| `mesh_miss` | linear | bvh | 2,934.67× | 995.94× |
| `distance_sparse` | brute | envelope | 8.97× | 6.76× |
| `distance_dense` | brute | envelope | 442.07× | 303.80× |
| `stamp_canvas` | brute | envelope | 422.46× | 282.39× |
| `stamp_window` | brute | envelope | 1.49× | 1.10× |
| `blur_small` | direct | columns | 3.08× | 2.80× |
| `blur_wide` | direct | columns | 531.95× | 424.39× |
| `crop_icon` | direct | integral | 6.65× | 5.86× |
| `crop_photo` | direct | integral | 429.61× | 564.94× |
| `ridge_local` | scan | queues | 0.68× | 0.69× |
| `ridge_wide` | scan | queues | 10.04× | 8.69× |
| `ridge_flat` | scan | queues | 6.59× | 6.15× |
| `bar` | quadratic | history | 233.53× | 288.13× |
| `dots` | quadratic | history | 207.23× | 340.85× |
| `diagonal` | quadratic | history | 185.91× | 238.93× |
| `pulses` | quadratic | history | 193.75× | 298.18× |
| `gaps` | quadratic | history | 208.41× | 341.72× |
| `diagonal_fee` | quadratic | history | 32.25× | 25.10× |
| `tight` | quadratic | history | 0.51× | 0.41× |

## Reproduce

Use CMake 3.30 or newer. From the repository root, choose a logical CPU available on the machine or omit the `taskset` prefix.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=g++
cmake --build build --parallel --target graphics_time graphics_heap upload_stats
taskset -c 6 build/graphics_time > time.csv
taskset -c 6 build/graphics_heap > heap.csv
build/upload_stats > upload-stats.csv
```

Repeat with `clang++` in a fresh build directory. Measurements used an AMD Ryzen 9 7945HX on Fedora 45 with GCC 16.2.1 and Clang 23.1.6, libstdc++ 16, C++26, `-O3 -DNDEBUG`, no LTO and logical CPU 6. The [timer](time.cpp) warms each method, doubles its batch size to reach 4 ms and shuffles the order for 11 rounds. One sample is the elapsed time divided by the batch call count. The [heap probe](heap.cpp) measures peak additional ordinary C++ allocation bytes in a separate process. It includes the result but excludes stack space, setup and any previously built index.

| Generator | Input per timed call |
| --- | --- |
| [Hull](hull.cpp) | 4,096 random points or 1,025 points on a parabola. A containment batch has 2,048 queries. |
| [Rays](rays.cpp) | 4,096 primitive queries or 1 or 512 rays against a 2,048-triangle mesh. |
| [Distances](distance.cpp) | 96 × 64 mask. Brush centers cover the canvas or a 4 × 4 window. |
| [Images](image.cpp) | 192 × 128 pixels. Blur radii 1 and 31. Crops of 5 × 5 and 80 × 60. |
| [Ridges](ridge.cpp) | 320 × 192 pixels. Radii 2 and 96 on noise, 24 on a flat image. |
| [Rows](frames.hpp) | 4,096 changed rows, except for the tight construction with 2,048. |

## All trials

Times are microseconds per invocation. Brackets give the 25th and 75th percentiles with inclusive linear interpolation. Heap peaks were identical across compilers. Rates in invocations per second are one million divided by the time in microseconds.

[GCC timing](results/graphics/gcc-time.csv) · [Clang timing](results/graphics/clang-time.csv) · [GCC heap](results/graphics/gcc-heap.csv) · [Clang heap](results/graphics/clang-heap.csv)

| Input | Method | GCC median [Q1, Q3] | Clang median [Q1, Q3] | Peak bytes |
| --- | --- | ---: | ---: | ---: |
| `hull_cloud` | jarvis | 95.23 [95.09, 95.33] | 113.28 [112.83, 113.49] | 384 |
| `hull_cloud` | andrew | 203.14 [196.82, 208.37] | 135.76 [134.43, 136.89] | 33,152 |
| `diameter_cloud` | pairs | 0.175 [0.174, 0.175] | 0.183 [0.183, 0.184] | 0 |
| `diameter_cloud` | calipers | 0.125 [0.124, 0.125] | 0.118 [0.118, 0.119] | 0 |
| `contains_cloud` | edges | 46.57 [46.47, 46.73] | 59.77 [59.74, 59.84] | 0 |
| `contains_cloud` | fan | 23.60 [23.46, 23.66] | 16.54 [16.51, 16.56] | 0 |
| `hull_chain` | jarvis | 1,059.68 [1,057.60, 1,061.46] | 1,254.11 [1,252.62, 1,255.74] | 24,576 |
| `hull_chain` | andrew | 31.75 [31.63, 31.84] | 26.75 [26.71, 26.80] | 32,776 |
| `diameter_chain` | pairs | 356.79 [355.68, 357.31] | 314.71 [314.34, 315.08] | 0 |
| `diameter_chain` | calipers | 6.349 [6.342, 6.441] | 6.756 [6.708, 6.776] | 0 |
| `contains_chain` | edges | 1,610.60 [1,605.85, 1,619.21] | 1,930.58 [1,930.28, 1,934.29] | 0 |
| `contains_chain` | fan | 47.71 [47.52, 47.75] | 24.53 [24.29, 24.66] | 0 |
| `ray_box` | faces | 36.20 [35.93, 36.83] | 52.30 [51.92, 52.51] | 0 |
| `ray_box` | slabs | 23.22 [23.03, 23.40] | 44.30 [44.13, 44.52] | 0 |
| `ray_triangle` | plane | 44.38 [44.29, 44.59] | 57.38 [57.34, 57.40] | 0 |
| `ray_triangle` | moller | 33.37 [33.23, 33.50] | 44.56 [44.51, 44.63] | 0 |
| `mesh_one` | linear | 8.186 [8.150, 8.215] | 7.410 [7.396, 7.420] | 0 |
| `mesh_one` | build_query | 107.75 [105.88, 108.81] | 85.80 [85.68, 86.16] | 294,912 |
| `mesh_one` | bvh | 0.062 [0.062, 0.063] | 0.094 [0.093, 0.094] | 0 |
| `mesh_batch` | linear | 4,179.36 [4,169.27, 4,188.27] | 3,757.87 [3,751.04, 3,766.77] | 0 |
| `mesh_batch` | build_query | 147.19 [141.16, 147.84] | 138.40 [136.78, 140.49] | 294,912 |
| `mesh_batch` | bvh | 32.13 [32.00, 33.14] | 49.86 [49.81, 50.00] | 0 |
| `mesh_miss` | linear | 4,224.48 [4,215.58, 4,238.14] | 3,855.82 [3,842.17, 3,865.32] | 0 |
| `mesh_miss` | build_query | 109.77 [107.65, 110.53] | 89.29 [88.93, 89.48] | 294,912 |
| `mesh_miss` | bvh | 1.440 [1.434, 1.481] | 3.872 [3.863, 3.890] | 0 |
| `distance_sparse` | brute | 125.37 [125.30, 126.00] | 93.95 [93.79, 94.06] | 49,408 |
| `distance_sparse` | envelope | 13.98 [13.93, 14.10] | 13.91 [13.85, 13.93] | 49,440 |
| `distance_dense` | brute | 10,290.50 [10,254.88, 10,331.46] | 7,373.25 [7,353.07, 7,378.00] | 65,536 |
| `distance_dense` | envelope | 23.28 [23.25, 23.45] | 24.27 [24.16, 24.35] | 51,456 |
| `stamp_canvas` | brute | 12,363.56 [12,336.84, 12,459.14] | 8,893.02 [8,887.68, 8,894.80] | 24,576 |
| `stamp_canvas` | envelope | 29.27 [28.98, 29.34] | 31.49 [31.37, 31.76] | 51,456 |
| `stamp_window` | brute | 35.06 [34.94, 35.19] | 26.95 [26.90, 26.98] | 24,576 |
| `stamp_window` | envelope | 23.49 [23.24, 23.69] | 24.44 [24.23, 24.53] | 51,456 |
| `blur_small` | direct | 120.77 [118.27, 125.48] | 121.57 [121.25, 126.70] | 24,576 |
| `blur_small` | integral | 47.37 [47.07, 47.82] | 53.68 [53.62, 53.76] | 223,752 |
| `blur_small` | columns | 39.16 [38.73, 39.43] | 43.39 [43.29, 43.56] | 26,112 |
| `blur_wide` | direct | 20,546.56 [20,351.25, 21,489.29] | 17,753.99 [17,738.55, 17,781.89] | 24,576 |
| `blur_wide` | integral | 47.12 [46.99, 47.19] | 53.53 [53.44, 53.63] | 223,752 |
| `blur_wide` | columns | 38.62 [38.43, 38.75] | 41.83 [41.66, 41.91] | 26,112 |
| `crop_icon` | direct | 241.03 [229.00, 257.00] | 212.23 [211.90, 212.49] | 0 |
| `crop_icon` | integral | 36.26 [36.16, 36.38] | 36.22 [36.12, 36.26] | 199,176 |
| `crop_photo` | direct | 8,023.90 [7,990.07, 8,077.33] | 9,807.26 [9,787.07, 9,828.04] | 0 |
| `crop_photo` | integral | 18.68 [18.59, 19.33] | 17.36 [17.32, 17.38] | 199,176 |
| `ridge_local` | scan | 343.58 [342.76, 346.21] | 357.83 [355.64, 358.38] | 251,136 |
| `ridge_local` | queues | 507.73 [504.91, 511.73] | 518.86 [516.11, 520.19] | 256,256 |
| `ridge_wide` | scan | 6,291.60 [6,282.70, 6,352.75] | 5,626.71 [5,610.68, 5,670.64] | 251,136 |
| `ridge_wide` | queues | 626.90 [623.34, 631.88] | 647.24 [645.83, 648.42] | 256,256 |
| `ridge_flat` | scan | 1,510.57 [1,508.19, 1,511.46] | 1,352.06 [1,349.09, 1,353.54] | 251,136 |
| `ridge_flat` | queues | 229.08 [228.63, 229.95] | 219.69 [219.45, 219.86] | 256,256 |
| `bar` | quadratic | 8,194.88 [8,171.13, 8,210.31] | 7,058.61 [7,046.15, 7,069.89] | 65,552 |
| `bar` | pelt | 95.25 [94.99, 95.63] | 22.31 [22.29, 22.38] | 32,840 |
| `bar` | gap_aware | 93.02 [92.02, 93.80] | 21.32 [21.25, 21.36] | 32,840 |
| `bar` | latest | 34.91 [34.79, 35.04] | 21.86 [21.82, 21.98] | 32,864 |
| `bar` | history | 35.09 [35.01, 35.26] | 24.50 [24.40, 24.55] | 32,864 |
| `dots` | quadratic | 8,148.57 [8,143.23, 8,172.91] | 6,977.88 [6,969.56, 6,984.41] | 114,696 |
| `dots` | pelt | 85.77 [85.51, 86.00] | 30.48 [30.46, 30.51] | 82,016 |
| `dots` | gap_aware | 83.93 [83.41, 84.37] | 29.50 [29.46, 29.52] | 82,016 |
| `dots` | latest | 38.88 [38.78, 38.95] | 19.47 [19.46, 19.54] | 81,984 |
| `dots` | history | 39.32 [39.18, 39.61] | 20.47 [20.45, 20.55] | 81,984 |
| `diagonal` | quadratic | 8,210.31 [8,205.56, 8,219.22] | 7,012.31 [6,999.25, 7,020.62] | 90,120 |
| `diagonal` | pelt | 41.94 [41.86, 42.08] | 39.75 [39.66, 39.78] | 57,440 |
| `diagonal` | gap_aware | 41.13 [41.09, 41.32] | 37.33 [37.25, 37.41] | 57,440 |
| `diagonal` | latest | 40.54 [40.48, 40.73] | 30.70 [30.68, 30.89] | 57,472 |
| `diagonal` | history | 44.16 [44.13, 44.24] | 29.35 [29.30, 29.38] | 57,472 |
| `pulses` | quadratic | 8,207.94 [8,180.63, 8,241.18] | 6,974.31 [6,967.19, 6,981.44] | 114,696 |
| `pulses` | pelt | 43.11 [43.07, 43.27] | 32.25 [32.21, 32.29] | 82,016 |
| `pulses` | gap_aware | 42.09 [41.98, 42.35] | 30.81 [30.75, 30.84] | 82,016 |
| `pulses` | latest | 40.15 [40.11, 40.40] | 25.56 [25.49, 25.62] | 82,048 |
| `pulses` | history | 42.36 [42.34, 42.42] | 23.39 [23.32, 23.43] | 81,984 |
| `gaps` | quadratic | 8,225.75 [8,199.03, 8,284.52] | 6,981.44 [6,966.00, 6,999.25] | 114,696 |
| `gaps` | pelt | 15,939.76 [15,908.89, 16,097.68] | 16,548.86 [16,516.80, 16,580.32] | 180,224 |
| `gaps` | gap_aware | 39.01 [38.75, 39.05] | 17.95 [17.93, 18.01] | 81,944 |
| `gaps` | latest | 39.05 [38.82, 39.42] | 19.39 [19.39, 19.50] | 81,952 |
| `gaps` | history | 39.47 [39.19, 39.58] | 20.43 [20.40, 20.49] | 81,952 |
| `diagonal_fee` | quadratic | 8,280.37 [8,259.59, 8,307.08] | 7,006.37 [6,999.84, 7,030.12] | 68,616 |
| `diagonal_fee` | pelt | 246.15 [245.53, 252.69] | 244.55 [244.27, 246.39] | 36,608 |
| `diagonal_fee` | gap_aware | 239.28 [237.82, 241.60] | 226.15 [225.41, 230.38] | 36,608 |
| `diagonal_fee` | latest | 227.71 [227.22, 228.39] | 228.19 [227.24, 228.82] | 36,864 |
| `diagonal_fee` | history | 256.76 [254.27, 259.76] | 279.09 [277.31, 281.84] | 36,864 |
| `tight` | quadratic | 2,115.21 [2,107.79, 2,129.16] | 1,876.26 [1,875.37, 1,878.64] | 32,824 |
| `tight` | pelt | 3,778.05 [3,763.80, 3,794.08] | 3,785.77 [3,782.50, 3,792.30] | 90,112 |
| `tight` | gap_aware | 3,689.60 [3,675.05, 3,703.25] | 3,521.00 [3,519.51, 3,526.04] | 90,112 |
| `tight` | latest | 3,466.38 [3,458.07, 3,483.89] | 3,608.26 [3,588.67, 3,626.37] | 114,688 |
| `tight` | history | 4,161.56 [4,158.59, 4,174.02] | 4,594.93 [4,577.71, 4,606.80] | 114,688 |
