# Reversals and whole-frame updates

[Chinese paper](../paper/ordered-updates.pdf) · [English paper](../paper/ordered-updates-en.pdf) · [All methods and inputs](results/turn/summary.csv) · [Raw trials](results/turn/samples.zip)

## Where the percent went

At fee 256 the [previous GCC result](dispatch.md) was 92.00 µs versus 91.09 µs for grouped one-sided pruning (G). The single shuttle has 3,072 rows, four base widths, and repeated changes of direction. The old two-sided path visits 43,229 entries against 48,066 for G. Of 40,808 eligible entries, 1,989 have equal spans and 637 are removed. Only 1,410 can skip division because their cap already equals their width. That leaves 39,398 divisions.

For an eligible start let X = D[j] − D[s] − 1, h be its height above row j and W its width. The old cap uses W + floor((X − hW) / h). The numerator fits 32 bits, but the divide waits for the area product, subtraction and narrowing. Directly dividing X by h is equivalent by integer translation. In the GCC build this allows the quotient to depend on the prefix difference and height alone. The other change loads the previous cap only when widths match. A positive width cannot match the initial zero sentinel, so that read always has a valid predecessor.

We varied code offsets by 0, 16, 32 and 48 bytes with three shuffled seeds each. The isolated controls used the same validation, 96 slots, flat tie rule and ungrouped scan. Before removing equal-span pruning, an independent dynamic scan checked that the one-sided peak of 34 fits this buffer **on this input**. Full entry points retain their normal storage and selection. The kernel measurements below come from the [interleaved study](results/turn/interleaved-summary.csv). The program requested a pinned group of Linux user-space performance counters and rejected multiplexed samples.

| GCC variant | µs | Cycles | Branches | Misses | Wins vs G / 12 |
| --- | ---: | ---: | ---: | ---: | ---: |
| G, full entry | 90.35 | 461,988 | 261,183 | 103 | - |
| Previous, full entry | 91.17 | 466,138 | 280,242 | 119 | 1 |
| Matched narrow kernel | 90.92 | 465,739 | 280,210 | 87 | 2 |
| Always divide the remainder | 91.78 | 470,237 | 236,331 | 86 | 1 |
| Direct, always divide | 87.98 | 450,313 | 236,331 | 84 | 12 |
| Direct, keep skip | 87.13 | 446,108 | 280,210 | 89 | 12 |
| Load prior cap on demand | 88.93 | 455,339 | 280,210 | 94 | 12 |
| Direct, always divide and load on demand | 85.45 | 438,048 | 239,402 | 87 | 12 |
| No equal-span removal | 101.38 | 520,075 | 212,245 | 67 | 0 |
| No removal, direct quotient | 92.09 | 471,569 | 215,316 | 76 | 1 |

Keeping the skip and changing only the quotient reduced cycles by 4.2% at identical branch counts. Eliminating the skip alone lost all 12 matches against the narrow kernel. The evidence points to the arithmetic dependency and carrying the previous cap. The counters cannot isolate the cost of a single instruction. The full prior entry beat G once in 12 processes. The historical 1% difference is small enough for the ranking to change. The [ordered pilot](results/turn/pilot.csv) also retained two losses for the combined kernel before the interleaved run.

## When an earlier cut can still win

For s < i, D[s] + F + A(s,j) ≥ D[i] + A(i,j). Split before i and use the optimal prefix. Let B include the final fee. If D[i] + A(i,j) reaches B, stop for this endpoint. At B + F the stronger inequality D[s] + A(s,j) ≥ D[j+1] holds. Every future extension then loses to a fresh cut after j, including ties. Advance the permanent lower bound to i.

The previous winner supplies a temporary lower bound only if every older eligible box grows by the same number of columns. For each side, either the new row stays within the winning edge or that edge already reaches the extreme over all remaining starts. Older boxes are at least as wide and taller, so their prices cannot rise less. A reversal can invalidate this test on the very next row. [Counterexamples](../tests/swing.cpp) exercise both errors at fees 4 and 256.

The first 16 rows screen for a strictly moving edge or width. This is a performance choice. Neither proof assumes a monotone future. A trial checks its budget at each endpoint and abandons the search beyond 48n visits, with at most n extra visits on that endpoint. Failure restarts the exact solver. The plain scan visited 62,517 entries. The guard passed on 2,278 of 3,072 steps, including initialization, reducing this to 48,672 visits with no division in the loop. The new loop still visits 606 more entries than G.

## Shuttle timing

Each comparison below is within a single build series. Times are median µs. The first series used a six-way comparison. Direct retained the skip and loaded the previous cap on demand. Reverse used a bounded backward search. Guard added the two stopping rules. The final four-way series reran the target with both frozen planners. They choose the same path on this input.

| Series | Method | GCC | Clang |
| --- | --- | ---: | ---: |
| target | G | 99.77 | 126.82 |
| target | prior | 101.44 | 108.99 |
| target | direct | 96.02 | 116.34 |
| target | reverse | 87.34 | 69.98 |
| target | guard | 73.61 | 57.95 |
| target | new | 73.48 | 57.99 |
| check | G | 89.90 | 115.21 |
| check | prior | 90.79 | 99.20 |
| check | first | 66.04 | 52.69 |
| check | new | 65.69 | 52.75 |

The final GCC G/new ratios range from 1.356 to 1.385 across nine processes. Prior/new ranges from 1.376 to 1.401. Peak ordinary heap in this case increased from 18 KiB for prior to 66 KiB for new. The previous solver used one cut array and fixed live storage. The guarded search also saves each prefix and its span. No hard time guarantee follows.

## Two sealed recording sets

The [first protocol](results/turn/protocol.md) and [solver](https://github.com/Micheanl/algo-sketchbook/tree/dff3a09d82791f8309964c5461e33371824a5fbe) preceded access to the [seven recordings](results/turn/frames/README.md). These 1,390 transitions exposed an expensive path at fee 12. GCC took 10.6% longer than G. The run scan restarted on 45 of 789 attempts. Disabling it in the matched guard control gave a G/guard ratio of 1.003. A separate [exploratory test](results/turn/screen.csv) stored the latest 8, 16 or 32 run heads in a circular buffer and restarted when a needed record was unavailable. None recovered the GCC loss at fee 12. This one-process development check used only nonempty pairs after unsealing. It is excluded from both holdout results.

The [revision](https://github.com/Micheanl/algo-sketchbook/tree/79fe4d27482feda0891386645a0f2015ab9b292b) locks the [second protocol](results/turn/confirmation.md). It limits grouped backward search to fees 1 through 3. On the fixed-capacity path through fee 256, GCC x86-64 uses the direct quotient with the skip and a deferred cap load. Direct was slower than prior on Clang at fee 256, so Clang keeps the narrow arithmetic. The [four fresh recordings](results/turn/replica/README.md) have 1,179 transitions. The original seven are now retests.

Each row compares summed times over all recordings in the indicated set. The columns divide the baseline by the tested version, so larger than one is faster. The two holdouts are separate. The seven-clip retest is shown to track the revision.

| Set | F | GCC vs G | GCC vs prior | Clang vs G | Clang vs prior |
| --- | ---: | ---: | ---: | ---: | ---: |
| First blind, seven | 3 | 1.016× | 1.010× | 1.221× | 1.067× |
| First blind, seven | 12 | 0.904× | 0.906× | 1.082× | 0.978× |
| First blind, seven | 256 | 1.110× | 1.002× | 1.269× | 0.989× |
| Revision retest, seven | 3 | 1.026× | 1.048× | 1.234× | 1.085× |
| Revision retest, seven | 12 | 1.016× | 1.020× | 1.093× | 0.996× |
| Revision retest, seven | 256 | 1.117× | 1.010× | 1.274× | 0.992× |
| Revision blind, four | 3 | 0.994× | 1.004× | 1.194× | 1.053× |
| Revision blind, four | 12 | 1.023× | 1.018× | 1.101× | 0.999× |
| Revision blind, four | 256 | 1.274× | 1.007× | 1.498× | 1.002× |

### Primary fee and individual cases

At F = 3, the revision finished 775 of 789 attempted run scans on the seven recordings and 427 of 432 on the four. None of the 2,569 pairs used the turning scan at any tested fee. The shuttle demonstrates the benefit on a synthetic reversal. The recording measurements assess the complete planner. The two sets include 429 empty updates and 611,842 changed rows. They retain the upstream canvas and all adjacent pairs. No timing includes GIF decoding, pixel comparison, display or network work.

| Set | Recording | GCC vs G | GCC vs prior | Clang vs G | Clang vs prior |
| --- | --- | ---: | ---: | ---: | ---: |
| blind | commits | 1.000× | 1.064× | 1.185× | 1.096× |
| blind | actions | 1.063× | 1.027× | 1.144× | 1.048× |
| blind | scroll | 1.139× | 0.908× | 1.970× | 0.959× |
| blind | list | 0.963× | 0.992× | 1.131× | 1.049× |
| blind | modal | 1.049× | 1.067× | 1.269× | 1.139× |
| blind | brush | 1.171× | 0.888× | 1.356× | 0.956× |
| blind | calendar | 1.128× | 1.083× | 1.212× | 1.082× |
| repeat | commits | 1.007× | 1.087× | 1.217× | 1.142× |
| repeat | actions | 1.064× | 1.075× | 1.144× | 1.068× |
| repeat | scroll | 1.162× | 1.138× | 2.018× | 1.107× |
| repeat | list | 0.968× | 1.002× | 1.141× | 1.045× |
| repeat | modal | 1.064× | 1.089× | 1.276× | 1.154× |
| repeat | brush | 1.214× | 1.043× | 1.377× | 1.014× |
| repeat | calendar | 1.135× | 1.140× | 1.215× | 1.105× |
| confirm | docker | 1.101× | 1.122× | 1.350× | 1.209× |
| confirm | chat | 1.163× | 1.298× | 1.170× | 1.247× |
| confirm | commands | 1.321× | 1.103× | 1.370× | 1.101× |
| confirm | platform | 0.957× | 0.966× | 1.144× | 1.005× |

On the second holdout the Flutter sample accounted for 76% of the revised GCC time at fee three. It took about 4.5% longer than G, enough to offset the other three wins. At fee 12 the small chat input lost to G on both compilers. At fee 256 the revision gained 1.274× on GCC and 1.498× on Clang over G, but only 1.007× and 1.002× over prior. Differences near one should be read cautiously.

The [summary](results/turn/summary.csv) includes every individual time, regression, range and peak for all fees, plus the 50 previously known cases. For the first frozen version these cases include 39 changing-span wins against G on each compiler. Three older full replays on GCC lost to G. The [first](results/turn/routes.csv), [retest](results/turn/repeat-routes.csv) and [second holdout](results/turn/confirm-routes.csv) audits check pair counts against the manifests, including empty transitions. The tiny column includes empty inputs.

## Reproduction

Run from the repository root. Use a free logical CPU in place of 6 or 8 as needed. Measurements used a Ryzen 9 7945HX under Fedora 45 with GCC 16.2.1, Clang 23.1.6, libstdc++ 16 and C++26 Release at `-O3 -DNDEBUG` without LTO. The machine was shared with background work, including builds during part of the first study. Compare only methods measured together. The runner rotates input and compiler order and shuffles methods in 11 rounds after warming and sizing batches to at least 4 ms. It verifies every plan against quadratic DP before timing. Each input uses the median of the process medians of per-call times. Ranges are paired across process seeds. Ratios of sums of separate input medians need not lie inside those ranges.

```sh
cmake -S . -B build-gcc -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=g++
cmake -S . -B build-clang -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=clang++
for b in build-gcc build-clang; do
    cmake --build "$b" --parallel --target all turn_time turn_heap confirm_time confirm_heap
    ctest --test-dir "$b" --output-on-failure
done
for study in target known blind check confirm repeat; do
    taskset -c 6 python3 bench/run_turn.py build-gcc build-clang build-results --study "$study"
done
python3 bench/summarize_turn.py build-results > build-results/summary.csv
python3 bench/summarize_turn.py | cmp - bench/results/turn/summary.csv
python3 bench/diagnose/counts.py
for study in first repeat confirm; do
    python3 bench/diagnose/routes.py "$study"
done
```

In the six-way build `new` denotes the first freeze. In the four-way build it denotes the revision and `first` denotes the earlier freeze. Use the exact referenced source revision for historical code layout. The four-way study uses the same clocks and seed schedule as its corresponding six-way comparison. For the separate Linux hardware study, use a full Git checkout with the earlier revision available and permission to count per-thread user events.

```sh
taskset -c 8 python3 bench/diagnose/run.py > build-results/counters.csv
python3 bench/diagnose/summarize.py < build-results/counters.csv
python3 bench/diagnose/summarize.py < bench/results/turn/interleaved.csv
```
