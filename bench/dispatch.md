# Changing spans and the cost of checking ties

[Chinese paper](../paper/ordered-updates.pdf) · [English paper](../paper/ordered-updates-en.pdf) · [Input protocol](results/dispatch/protocol.md) · [All results](results/dispatch/summary.csv)

The original comparison used grouped one-sided pruning (G) and the previous grouped two-sided scan (R). Both contracted runs. On Clang, G still saved time. This study measures that gap under matched wrappers, then evaluates a new plan-only implementation. The old scan is retained as a reference for full candidate tables.

## Why G won on Clang

On the eleven existing replays, G visited 110,264 entries and R visited 104,026. R still ran 54,449 equal-width tests. Of 3,919 equal-width encounters, only 3,005 eliminated a record. A diagonal with 4,096 rows produced 6,142 checks and no eliminations. The candidate reduction depends on the geometry, not simply the presence of repeated rows.

In the Clang 23.1.6 Release binary, the old small-fee R loop compares width against the prior record and conditionally compares the cap. Two conditional jumps implement the check. G proceeds directly to compaction. R carries both values to the next iteration and the disassembly shows extra stack loads and stores. The first benchmark also had different inlining decisions at the entry points. The matched experiment therefore instantiates both scans through the same wrapper and repeats R with a seven-slot buffer. This is evidence of extra work. It does not identify branch misprediction rates or assign exact cycle counts.

The table sums the medians for the original eleven replays, in µs. All controls in this table used F = 3. The methods were compared in a single binary per compiler.

| Frozen experiment | GCC | Clang |
| --- | ---: | ---: |
| `history` | 1,030.99 | 742.81 |
| `grouped_h` | 488.38 | 465.83 |
| `old_r` | 495.02 | 497.00 |
| `same_space` | 518.81 | 494.68 |
| `record` | 490.08 | 474.73 |
| `ties` | 490.70 | 483.10 |
| `simple` | 481.98 | 459.90 |
| `small_h` | 494.35 | 455.11 |
| `relative` | 429.24 | 404.45 |
| `pairs` | 441.40 | 414.80 |
| `adaptive` | 441.76 | 415.58 |

- `history` uses the original one-sided solver. `grouped_h` is G. `old_r` is the previous R. `same_space` gives R the seven slots of G.
- `record` simplifies the same-span test for fees up to three. `ties` shifts the singleton price down by one before scanning older starts, restoring the unit only if the singleton wins. `simple` combines both. `small_h` is G with the same tie change.
- `relative` keeps savings, permits one column of growth only when justified and stores the newest start separately. `pairs` tries a short-group certificate first and restarts once with the relative solver if inconclusive. Both controls use the previous R outside fee three.
- `adaptive` is the frozen planner. It also recognizes regular motion and can certify singleton plans for other fees. The frozen solver chose the relative scan on 624 of the 637 original nonempty frame pairs and the short plan on 13. No timing result selects a solver during a call.

Two counterexamples show why the equality test matters. For left-aligned widths 2, 3, 1 the two older spans have caps 4 and 3 at the last row. The second entry drops. For widths 1, 3, 2 the caps are 3 and 4, so both stay. Neither input repeats an adjacent interval.

## What was held out

The implementation of the first solver was frozen before opening the new cases. The published source at [c901ce9](https://github.com/Micheanl/algo-sketchbook/tree/c901ce91b16fc189cf901cb45bb349ae56604367) omits local notes from the source files. The earlier eleven replays are development data now. In each fee stratum the new inputs comprise eleven generated streams and two batches of changing-row fragments. The sample construction and the checksum commitment are in the [input notes](results/dispatch/README.md).

A slow first result on short problems motivated [the second version](https://github.com/Micheanl/algo-sketchbook/tree/14e78ab83b7038f8262d95db336bf9a1a138b713). It compares a small backward DP capped at 24 rows with a scan that skips the run loop when validation finds no equal neighbors. The threshold was selected experimentally. [The release](https://github.com/Micheanl/algo-sketchbook/tree/84b35962e8df76c65c440e2fbb82e3da612c98f6) adds a monotone-endpoint solver above fee three. Both follow-ups use the same inputs again. Their results are retests.

## All changing-span cases

Ratios divide the time of G by the indicated planner in the same run series. Values below one favor G. Each aggregate is the sum of stream medians for G divided by the corresponding sum for the new solver. The first three pairs of columns separate the frozen measurement, short-input revision and release.

### Fee 3

| Input | Blind GCC | Blind Clang | Retest GCC | Retest Clang | Release GCC | Release Clang |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| shuttle | 1.002× | 1.030× | 1.304× | 1.187× | 1.256× | 1.203× |
| iris | 0.949× | 0.928× | 1.177× | 1.043× | 1.145× | 1.038× |
| ledges | 1.061× | 1.062× | 1.353× | 1.223× | 1.321× | 1.199× |
| drift | 0.940× | 1.012× | 1.214× | 1.187× | 1.155× | 1.159× |
| field | 1.410× | 1.386× | 1.497× | 1.393× | 1.402× | 1.327× |
| walk | 1.019× | 1.008× | 1.367× | 1.166× | 1.277× | 1.162× |
| docks | 0.956× | 1.019× | 1.238× | 1.155× | 1.188× | 1.182× |
| teeth | 0.868× | 0.960× | 1.153× | 1.144× | 1.107× | 1.125× |
| taper | 1.408× | 1.435× | 1.766× | 1.584× | 1.688× | 1.622× |
| ties | 2.030× | 1.991× | 2.088× | 1.980× | 2.016× | 1.987× |
| remote | 2.642× | 2.668× | 2.795× | 2.754× | 2.676× | 2.671× |
| All generated | 1.147× | 1.176× | 1.441× | 1.324× | 1.378× | 1.318× |
| artboards_chains | 1.201× | 1.180× | 2.442× | 2.247× | 2.279× | 2.309× |
| grid_chains | 1.283× | 1.331× | 2.067× | 2.131× | 1.967× | 2.124× |
| All fragments | 1.279× | 1.323× | 2.083× | 2.136× | 1.980× | 2.130× |

### Fee 12

| Input | Blind GCC | Blind Clang | Retest GCC | Retest Clang | Release GCC | Release Clang |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| shuttle | 1.025× | 1.013× | 1.057× | 1.140× | 1.068× | 1.152× |
| iris | 0.944× | 1.003× | 0.987× | 1.107× | 1.037× | 1.112× |
| ledges | 1.210× | 1.289× | 1.282× | 1.433× | 1.335× | 1.447× |
| drift | 1.047× | 1.010× | 1.147× | 1.158× | 1.873× | 1.631× |
| field | 1.159× | 1.013× | 1.238× | 1.176× | 1.154× | 1.160× |
| walk | 1.116× | 1.153× | 1.166× | 1.265× | 1.184× | 1.273× |
| docks | 1.123× | 1.034× | 1.120× | 1.164× | 1.159× | 1.147× |
| teeth | 1.139× | 1.032× | 1.116× | 1.210× | 1.104× | 1.211× |
| taper | 2.299× | 2.535× | 2.359× | 2.832× | 2.338× | 2.822× |
| ties | 1.183× | 1.046× | 1.200× | 1.202× | 1.159× | 1.176× |
| remote | 3.226× | 2.408× | 2.745× | 2.394× | 2.573× | 2.412× |
| All generated | 1.303× | 1.320× | 1.342× | 1.474× | 1.391× | 1.505× |
| artboards_chains | 1.117× | 1.430× | 2.951× | 2.963× | 2.965× | 3.148× |
| grid_chains | 1.021× | 1.243× | 2.195× | 2.438× | 2.188× | 2.429× |
| All fragments | 1.026× | 1.252× | 2.224× | 2.459× | 2.219× | 2.457× |

### Fee 256

| Input | Blind GCC | Blind Clang | Retest GCC | Retest Clang | Release GCC | Release Clang |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| shuttle | 0.977× | 1.054× | 0.986× | 1.156× | 0.990× | 1.152× |
| iris | 1.041× | 1.139× | 1.046× | 1.233× | 1.059× | 1.194× |
| ledges | 1.237× | 1.321× | 1.287× | 1.428× | 1.283× | 1.454× |
| drift | 0.869× | 0.962× | 0.917× | 1.079× | 2.733× | 3.232× |
| field | 1.093× | 1.036× | 1.233× | 1.172× | 1.182× | 1.146× |
| walk | 2.346× | 2.661× | 2.299× | 2.837× | 2.310× | 2.927× |
| docks | 1.233× | 1.301× | 1.261× | 1.431× | 1.300× | 1.430× |
| teeth | 1.050× | 1.029× | 1.123× | 1.199× | 1.097× | 1.227× |
| taper | 3.035× | 3.381× | 2.985× | 3.666× | 2.994× | 3.676× |
| ties | 1.067× | 1.034× | 1.182× | 1.219× | 1.156× | 1.178× |
| remote | 3.228× | 2.446× | 2.707× | 2.358× | 2.652× | 2.402× |
| All generated | 1.501× | 1.648× | 1.510× | 1.796× | 1.630× | 1.907× |
| artboards_chains | 1.110× | 1.414× | 2.589× | 2.798× | 2.645× | 2.959× |
| grid_chains | 0.986× | 1.201× | 1.746× | 1.910× | 1.767× | 1.913× |
| All fragments | 0.992× | 1.211× | 1.777× | 1.944× | 1.800× | 1.950× |

The generated streams ledges, docks and remote include empty rows. The other eight streams have consecutive y coordinates. A gap can rule out all extensions even with equal x spans. The real fragments always have consecutive y coordinates. Their selected boundaries reset the DP, so they cannot stand in for complete updates.

## Residual regressions

In the release comparison with G, the GCC shuttle case at fee 256 was slightly slower. Inspect the ratios against the previous two-sided scan as well. On short inputs, the new planner may finish before it needs a frontier. On irregular cases a late certificate failure costs an extra scan. The plan-only measurements do not include emitting every intermediate frontier.

The following table includes every release result slower than either matched baseline. Times are per input or per complete batch. The range is the minimum and maximum paired G/release ratio across seeds.

| Compiler | Input | Release µs | G/release | R/release | G ratio range |
| --- | ---: | ---: | ---: | ---: | ---: |
| gcc | artboards | 37.14 | 0.984× | 1.021× | 0.967 to 0.990 |
| gcc | shuttle_f256 | 92.00 | 0.990× | 1.019× | 0.989 to 0.997 |
| gcc | iris_f256 | 192.83 | 1.059× | 0.965× | 1.031 to 1.059 |
| gcc | taper_f256 | 101.98 | 2.994× | 0.998× | 2.987 to 2.998 |
| gcc | bar | 5.36 | 0.977× | 0.950× | 0.977 to 0.977 |
| gcc | tight | 3.13 | 0.846× | 0.833× | 0.846 to 0.846 |
| clang | tight | 2.77 | 0.921× | 0.935× | 0.921 to 0.921 |

## Original UI batches and earlier stress cases

The first eleven rows are full nonempty frame-pair replays. The last eight are known synthetic cases, measured with a single seed. The `dots` generator happened to repeat one pair, and `gaps` repeats horizontal spans at nonconsecutive coordinates. They are excluded from the strictly changing set.

| Input | GCC µs | GCC G/new | GCC R/new | Clang µs | Clang G/new | Clang R/new |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| launcher | 2.60 | 1.098× | 1.069× | 2.41 | 1.164× | 1.202× |
| sidebar | 36.18 | 1.018× | 1.038× | 33.88 | 1.068× | 1.139× |
| suggestions | 15.69 | 1.087× | 1.110× | 14.41 | 1.138× | 1.170× |
| terminal | 40.46 | 1.034× | 1.070× | 38.49 | 1.052× | 1.170× |
| launcher_tail | 7.87 | 1.064× | 1.069× | 7.26 | 1.156× | 1.187× |
| sidebar_tail | 32.50 | 1.006× | 1.013× | 30.82 | 1.062× | 1.122× |
| suggestions_tail | 43.54 | 1.003× | 1.022× | 42.29 | 1.090× | 1.122× |
| terminal_tail | 130.46 | 1.046× | 1.062× | 127.02 | 1.116× | 1.187× |
| artboards | 37.14 | 0.984× | 1.021× | 33.94 | 1.035× | 1.125× |
| grid | 99.09 | 1.112× | 1.123× | 94.41 | 1.160× | 1.228× |
| sections | 14.02 | 1.089× | 1.132× | 13.02 | 1.116× | 1.203× |
| bar | 5.36 | 0.977× | 0.950× | 4.65 | 1.069× | 1.072× |
| dots | 15.57 | 1.399× | 1.458× | 16.11 | 1.377× | 1.467× |
| diagonal | 6.65 | 4.849× | 5.421× | 7.04 | 4.530× | 5.090× |
| pulses | 17.04 | 1.506× | 1.602× | 17.93 | 1.444× | 1.588× |
| gaps | 7.29 | 2.882× | 3.029× | 8.21 | 2.866× | 3.069× |
| diagonal_fee | 5.96 | 36.772× | 41.219× | 5.88 | 49.528× | 58.646× |
| tight | 3.13 | 0.846× | 0.833× | 2.77 | 0.921× | 0.935× |
| alternating_32 | 2.89 | 310.017× | 370.766× | 2.44 | 494.395× | 602.696× |

## Reproduction

On Fedora 45 the test machine used a Ryzen 9 7945HX, GCC 16.2.1 and Clang 23.1.6 with libstdc++ 16. Use a free logical CPU in place of 6 as needed. The runner is offline and verifies the input digests. Each executable checks every cost and complete sequence of cuts against the quadratic reference before timing. The data checks are outside the timer. Validation, selection, any failed trial pass, reconstruction and destruction are timed.

```sh
cmake -S . -B build-gcc -DCMAKE_CXX_COMPILER=g++ -DCMAKE_BUILD_TYPE=Release
cmake -S . -B build-clang -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=Release
for b in build-gcc build-clang; do
    cmake --build "$b" --parallel --target all dispatch_time dispatch_heap retime_time retime_heap moving_time moving_heap
    ctest --test-dir "$b" --output-on-failure
done
taskset -c 6 python3 bench/run_dispatch.py build-gcc build-clang build-results
taskset -c 6 python3 bench/run_dispatch.py build-gcc build-clang build-results/final --retime
taskset -c 6 python3 bench/run_dispatch.py build-gcc build-clang build-results/moving --moving
python3 bench/summarize_dispatch.py build-results > build-results/summary.csv
```

Release builds used C++26 and `-O3 -DNDEBUG` with no LTO. The harness alternates compiler order, rotates the input order and shuffles methods using seeds 317, 1367 and 4919 in fresh processes. After warmup it doubles the batch until it lasts at least 4 ms. It takes the median of 11 per-call batch means within each process and the median across three processes. These are same-machine comparisons, not independent hardware samples. The machine was not isolated from background work. Treat differences near one as small, even if every seed has the same sign.

Raw timings and ordinary heap measurements are in [samples.zip](results/dispatch/samples.zip). The [summary](results/dispatch/summary.csv) includes times, throughput ratios, paired ranges and peak bytes for each phase. [Counts](results/dispatch/counts.csv) describe the initial scan and selection decisions, not processor events. Separate measurements compare code generations, so compare methods within a phase. For exact historical compiler output, use the indicated commit for that phase.
