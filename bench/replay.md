# Why a shorter list took longer

This page describes the earlier run solver. See [the changing-span study](dispatch.md) for the current implementation.

The [earlier experiment](frontier.md) counted the states **left after pruning**. The old two-pass code had to visit many more states to produce that list. The [new implementation](../include/sketch/runs.hpp) works on runs of identical adjacent rows and delays a comparison until the following run starts. It returns the same cost and the same ordered cut indices. See the proofs in the [English](../paper/ordered-updates-en.pdf) or [Chinese](../paper/ordered-updates.pdf) manuscript.

## Count the work before timing it

The first four clips contain 169 nonempty frame pairs and 21,766 changed rows. The numbers below count source-level loop entries and quotient evaluations. They do not count instructions or CPU cycles.

| Implementation | Cumulative survivors | First pass | Second pass | Visits | Width quotients |
| --- | ---: | ---: | ---: | ---: | ---: |
| Original one-sided H | 51,750 | 51,355 | 0 | 51,355 | 29,984 |
| Previous two-sided R | 30,218 | 29,961 | 51,727 | 81,688 | 52,257 |
| Optimized R | Same logical R if queried | 21,281 | 0 | 21,281 | 0 general divisions at F = 3 |

For each frame start the prior list size at zero. H checks the prior list, computes a quotient only for surviving old entries and appends a fresh one. R first updates each prior entry, then rechecks the entire list plus the new row. Its second pass evaluates a quotient even for the new singleton. Empty row gaps add 530 more quotient evaluations. R retains **41.6% fewer** states than H but enters a candidate loop **59.1% more** often. The optimized visit count excludes a linear pass over input rows to recognize runs, validation and reconstruction. Summed list sizes, loop visits and elapsed time measure different things.

## What changed

- A positive-fee optimum cannot cut between identical contiguous rows. Moving a cut toward the wider group saves area. When widths tie, moving the boundary later wins under the tie rule. Never coalesce across an empty row. At fee zero all rows are separate.
- 10,646 runs replace 21,766 iterations of the recurrence on the tuning clips. Only run ends need predecessor entries. The allocated predecessor array still has one 32-bit element per row.
- The next actual cut has the same prefix cost and at least the height of the previous virtual cut. The next scan can enforce both. A provisional list can contain **five** entries at F = 3, even though at most **four** are reachable. The plan-only API avoids constructing each logical frontier. [Tests](../tests/runs.cpp) explicitly reconstruct it, including prefixes inside a run.
- For 0 < F ≤ 3, a feasible old start at gap g ≥ 3 has no room for another column. The other denominators are 1 and 2. Use a five-entry buffer and exact shifts. Larger fees use a growable buffer and integer division.

## Ten methods

| Name | Change under test |
| --- | --- |
| `history` | Original one-sided `plan_uploads`, unchanged. |
| `eager` | Previous two-sided implementation, including virtual pruning on every row. |
| `eager_fixed` | Same two passes with a fixed-capacity candidate vector. |
| `eager_shift` | Same two passes with capped quotient comparisons for small fees. |
| `deferred` | Single pass per row. Dynamic buffer, cached vertical coordinate, 32-bit parents, ordinary division. |
| `grouped` | Add run contraction to deferred. |
| `fixed` | Add fixed storage for the small-fee case. |
| `no_runs` | All final changes except run contraction. |
| `grouped_h` | Same optimized kernel with the equal-span test disabled. A stronger one-sided control using seven slots. |
| `fast` | Public `plan_frontier`. Run contraction, deferred tests, fixed storage and bounded arithmetic when applicable. |

At F > 3, `eager_fixed` and `eager_shift` fall back to `eager`. The `grouped`, `fixed` and `fast` configurations also coincide there, as do `deferred` and `no_runs`. Small timing differences between identical kernels are noise.

## What the experiments say

The [frozen solver and harness](https://github.com/Micheanl/algo-sketchbook/tree/9d66d594bbe5dbe3ffd3f5a3340a71bcccc56b8c) were chosen using the first four clips only. The seven evaluation inputs consist of later transitions from those recordings and three different projects. [Source selection, checksums and limitations](results/replay/README.md) are recorded separately.

Each number below is the sum of per-clip median times in µs for a single replay of that split. The four tuning prefixes and the seven unseen inputs have different numbers of frames. Compare methods within a column.

| Method | GCC tuning | GCC unseen | Clang tuning | Clang unseen |
| --- | ---: | ---: | ---: | ---: |
| `history` | 228.00 | 793.41 | 168.71 | 572.29 |
| `eager` | 357.98 | 1,228.79 | 183.64 | 662.62 |
| `eager_fixed` | 411.15 | 1,419.36 | 187.16 | 659.79 |
| `eager_shift` | 320.83 | 1,105.88 | 181.19 | 677.86 |
| `deferred` | 190.15 | 651.59 | 175.19 | 600.38 |
| `grouped` | 106.57 | 417.20 | 115.76 | 444.86 |
| `fixed` | 97.75 | 381.52 | 107.90 | 416.58 |
| `no_runs` | 132.15 | 463.88 | 146.91 | 497.35 |
| `grouped_h` | 97.31 | 384.90 | 94.97 | 372.88 |
| `fast` | 97.97 | 381.56 | 101.71 | 393.37 |

The `deferred` rewrite also changes memory layout and the order of checks. To separate scheduling, a [matched auxiliary test](schedule.cpp) uses the same dynamic record type, parent array, exact division and ungrouped rows on both sides. It compares immediate virtual filtering with waiting until the next real cut. In a single 11-round run on the four tuning prefixes, total time went from 253.72 to 263.70 µs on GCC and from 245.86 to 197.65 µs on Clang. Deferral alone did not give a portable speedup. [GCC data](results/replay/gcc-schedule.csv) · [Clang data](results/replay/clang-schedule.csv).

The most consistent isolated gain was grouping identical consecutive spans. Compare `deferred` with `grouped`, or `no_runs` with `fast`. Removing the general division alone did little for GCC on the optimized path. Fixed storage alone did not save the old two-pass solver. On the unseen set `grouped_h` was close to `fast` on GCC and faster on Clang. The speedup over the original H cannot be credited solely to the two-sided theorem.

## Clip-level results

Times in µs cover all nonempty transitions in a clip. The brackets give the minimum and maximum H/fast ratio over five paired process medians. The ranges are descriptive, not confidence intervals.

### GCC

| Trace | Frames | Rows | Runs | H | Eager | Fast | H/fast [range] |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| launcher | 8 | 510 | 316 | 5.63 | 8.52 | 2.73 | 2.06× [2.05, 2.08] |
| sidebar | 38 | 7816 | 4278 | 80.37 | 128.45 | 36.67 | 2.19× [2.16, 2.21] |
| suggestions | 59 | 3980 | 1616 | 42.85 | 65.77 | 17.05 | 2.51× [2.49, 2.60] |
| terminal | 64 | 9460 | 4436 | 99.16 | 155.24 | 41.53 | 2.39× [2.36, 2.39] |
| launcher_tail | 44 | 1828 | 825 | 20.50 | 30.36 | 8.26 | 2.48× [2.47, 2.49] |
| sidebar_tail | 50 | 6157 | 3762 | 66.60 | 101.91 | 32.34 | 2.06× [2.04, 2.06] |
| suggestions_tail | 85 | 8112 | 5127 | 89.79 | 138.10 | 43.85 | 2.05× [2.03, 2.47] |
| terminal_tail | 131 | 32907 | 14005 | 350.48 | 549.88 | 138.21 | 2.54× [2.44, 2.54] |
| artboards | 35 | 5473 | 4142 | 60.84 | 91.18 | 36.27 | 1.68× [1.63, 1.69] |
| grid | 63 | 15886 | 13762 | 176.76 | 273.90 | 107.30 | 1.65× [1.63, 1.66] |
| sections | 60 | 2542 | 1663 | 28.44 | 43.47 | 15.33 | 1.86× [1.85, 1.92] |

### Clang

| Trace | Frames | Rows | Runs | H | Eager | Fast | H/fast [range] |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| launcher | 8 | 510 | 316 | 4.41 | 4.46 | 2.78 | 1.59× [1.57, 1.90] |
| sidebar | 38 | 7816 | 4278 | 58.34 | 65.36 | 38.39 | 1.52× [1.51, 1.52] |
| suggestions | 59 | 3980 | 1616 | 33.34 | 33.51 | 17.12 | 1.95× [1.93, 1.99] |
| terminal | 64 | 9460 | 4436 | 72.63 | 80.31 | 43.42 | 1.67× [1.67, 1.69] |
| launcher_tail | 44 | 1828 | 825 | 17.11 | 16.12 | 8.40 | 2.04× [2.01, 2.04] |
| sidebar_tail | 50 | 6157 | 3762 | 48.45 | 51.58 | 33.26 | 1.46× [1.45, 1.49] |
| suggestions_tail | 85 | 8112 | 5127 | 65.47 | 69.24 | 44.35 | 1.48× [1.44, 1.48] |
| terminal_tail | 131 | 32907 | 14005 | 252.79 | 292.45 | 143.89 | 1.76× [1.74, 1.78] |
| artboards | 35 | 5473 | 4142 | 45.54 | 50.41 | 38.18 | 1.19× [1.13, 1.20] |
| grid | 63 | 15886 | 13762 | 122.09 | 159.25 | 110.01 | 1.11× [1.09, 1.13] |
| sections | 60 | 2542 | 1663 | 20.84 | 23.57 | 15.28 | 1.36× [1.35, 1.37] |

## Where it loses

With no identical neighbors the run detector has little to do. The per-row validation and grouping work remain. These constructed inputs use one 11-round measurement per compiler. Ratios below one favor the baseline. In particular the high-fee alternating case retains all candidates.

| Case | F | Rows | Runs | H/fast GCC | H/fast Clang | Eager/fast GCC | Eager/fast Clang |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| bar | 3 | 4096 | 1 | 7.10× | 4.85× | 12.08× | 5.07× |
| dots | 3 | 4096 | 4095 | 1.81× | 0.86× | 3.07× | 1.28× |
| diagonal | 3 | 4096 | 4096 | 1.38× | 0.88× | 2.22× | 1.31× |
| pulses | 3 | 4096 | 4096 | 1.59× | 0.83× | 2.59× | 1.33× |
| gaps | 3 | 4096 | 4096 | 1.80× | 0.87× | 3.17× | 1.41× |
| diagonal_fee | 256 | 4096 | 4096 | 1.03× | 0.82× | 1.47× | 0.98× |
| tight | 1023 | 2048 | 3 | 1603.92× | 1705.85× | 12.93× | 7.85× |
| alternating_32 | 1179648 | 1024 | 1024 | 0.98× | 0.79× | 1.68× | 1.19× |

## Reproduce

Build both compilers in separate directories. The zipped traces contain numerical intervals only. No network access, GPU or desktop application is needed. The runner checks each solver against the full quadratic DP before each timed case, verifies checksums, alternates compiler order and rotates the input order. It measures regular heap allocations in a separate process. Peak bytes exclude the stack buffer and the input.

```sh
cmake -S . -B build-gcc -DCMAKE_CXX_COMPILER=g++ -DCMAKE_BUILD_TYPE=Release
cmake -S . -B build-clang -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=Release
for b in build-gcc build-clang; do
    cmake --build "$b" --parallel --target all replay_time replay_heap schedule_time
    ctest --test-dir "$b" --output-on-failure
done
taskset -c 6 python3 bench/run_replays.py build-gcc build-clang build-results
python3 bench/summarize_replays.py build-results > build-results/summary.csv
python3 -m zipfile -e bench/results/frontier/rows.zip build-results/prefix
taskset -c 6 build-gcc/schedule_time build-results/prefix/*.txt
taskset -c 6 build-clang/schedule_time build-results/prefix/*.txt
```

Replace CPU 6 with an available logical core. Recorded on Fedora 45, Ryzen 9 7945HX, GCC 16.2.1 and Clang 23.1.6 with libstdc++ 16. C++26 Release builds used -O3 without LTO or host-specific instruction flags. Five fresh processes per compiler used shuffle seeds 981, 1367, 2819, 4919 and 7919. After warmup, the batch size doubles until a batch lasts at least 4 ms. Take the median of 11 batch means in each process, then the median of the five process results for each input and method. A group speedup divides the sum of reference medians by the sum of optimized medians.

Input extraction and the correctness oracle are outside the timer. Each call includes validation, DP, reconstruction and result destruction. The collected numbers measure a CPU planner on recorded UI changes. They exclude network transport, GPU upload and the cost of finding changed pixels.

[Summary](results/replay/summary.csv) · [Loop counts](results/replay/counts.csv) · [GCC time](results/replay/gcc-time.csv) · [Clang time](results/replay/clang-time.csv) · [GCC heap](results/replay/gcc-heap.csv) · [Clang heap](results/replay/clang-heap.csv) · [GCC synthetic](results/replay/gcc-synthetic.csv) · [Clang synthetic](results/replay/clang-synthetic.csv)
