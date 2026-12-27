# Reversing spans and a full-frame holdout

The public checkout before this experiment is [39108aa](https://github.com/Micheanl/algo-sketchbook/tree/39108aa0fa673a918c0c8472a17a2f7766530fd6). All of its inputs and timing results are development data. The target is the 3,072-row shuttle at fee 256 with GCC. Its result is a retest. Also rerun all 39 changing-span cases and 11 existing replays as development checks. Do not combine these with the holdout.

A separate curator has sealed seven screen recordings, one per project outside the earlier sample. The project selection preceded difference extraction. No planner ran on those inputs during selection. This is a local split within one study, without external preregistration. Freeze the code and this protocol before revealing the traces to the implementer.

| Curator file | SHA-256 |
| --- | --- |
| selection.json | 6bfffba1b05b22d2e53137cbb7ee2a74081f5ca6ddd0cb8a10d75d30ed1438f0 |
| frames.zip | 115994728f6e8cf99635cea9f4635bf5c12131f2b08bb77f6b1b1a2d26ea9436 |
| sources.json | a1b1240b0547a22feb2b8a082f0fb2fadac8a9ace6ad8bda2f9ccef3e3836045 |

Use all adjacent composited RGBA frame pairs in source order, including unchanged pairs. No wraparound, spatial crop, segment resets inside a frame, duration weighting, or source exclusions. For each changed y use the tight half-open span of all differing pixels on that row. Time the planner on the complete input for each pair, summed over a recording. Cross-check the entire cost and ordered cut vector against independent quadratic DP outside every timer. Include validation, failed attempts, reconstruction, allocation and destruction. Decoding, finding differences, rendering and transport are outside the timer.

G is the grouped one-sided solver. Prior is the previous public algorithm. Direct changes cap arithmetic and the previous cap lookup on the fixed-buffer path. Reverse uses the plain bounded reverse scan on selected changing spans. Guard adds the growth test and the permanent bound. New is the selected implementation, adding grouped backward scans at fees up to 12. Use the same implementation with both compilers. Do not switch methods based on holdout timing.

Use Release C++26 on a single logical CPU. Each process warms up, doubles repetitions per method to reach at least 4 ms, then shuffles the methods in each of 11 rounds. Rotate input order and alternate compiler order across processes. Use nine process seeds for the target, three for development and five for blind inputs, exactly as in the runner. No trimming. Summarize each input by the median of process medians of per-call times. Divide sums of input medians for aggregate speedups. Report paired process ratio ranges and individual regressions. These ranges describe repeatability on this machine.

Primary comparisons are G/new and prior/new for the GCC target and for the aggregate of the seven whole recordings at fee 3 under each compiler. Repeat at fees 12 and 256 as sensitivity checks. Values above one favor the new planner. Call the target regression resolved on this machine only if both target ratios exceed one in every process. List each clip even if the aggregate improves. Any solver change after unsealing requires marking subsequent measurements as retests.
