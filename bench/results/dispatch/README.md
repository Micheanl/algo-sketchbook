# Changing-span data

The [test protocol](protocol.md) and [input archive](inputs.zip) belong to the initial evaluation. The SHA-256 digest of the archived `SHA256SUMS` file is `58242d836f1a6c0c840c9794fb445c40afba52d35d4a45e2bd36f2c2c311d07d`. It was recorded before measuring these cases. This was an internal split, without third-party preregistration.

The archive contains the source manifests, generators and verification scripts alongside numeric traces. Use `python3 -m zipfile -e bench/results/dispatch/inputs.zip build/inputs` to inspect the files. No original media is bundled. The sources are additional transitions from the same pinned [Penpot and virtua recordings](../replay/README.md). Every chain starts with fresh state. Separating the chains changes the allowed cuts, so these timings cannot predict a full-frame speedup.

[Compiled summary](summary.csv) · [Raw timing and heap samples](samples.zip) · [Reference loop counts](counts.csv) · [Results and reproduction](../../dispatch.md)

Inside the sample archive, the top level is the frozen round. The `final/` subdirectory records the first retest and `moving/` the release retest. Each phase includes separate GCC and Clang timings and peak allocations. The known inputs are one 11-round run per compiler. The other inputs have three processes per compiler, each with 11 shuffled rounds. The `counts.csv` columns for shortcut usage describe the frozen dispatcher only. The visit counts describe the previous pair of matched solvers, regardless of the path taken by the release.
