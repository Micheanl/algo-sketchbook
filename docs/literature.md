# Priority check and review notes

**Verdict.** I did not find an earlier statement of the 2F + 1 bound for the specified one-sided survivor set. The objective, prefix recurrence and general pruning ideas have substantial prior art. The result worth checking is the deterministic count with its exact tie convention, followed by the two-sided count and its matching construction. Priority remains unverified.

This is a targeted literature review. I searched public scholarly and web indexes, including arXiv full text, using the problem in different representations. Query families included “functional pruning candidate count penalty worst case”, “minimum bounding rectangle ordered partition”, “renegotiation bandwidth peak fixed costs”, “integer bit width block dynamic programming”, “area weighted rectangle cover”, “RFB dirty rectangles”, and variants of “2F+1” and “2/3”. I checked equations and theorem statements in the primary sources below. No claim is made about unindexed work or exhaustive coverage of conference proceedings, patents, unpublished work or all languages.

## What is already known?

| Source and locator | Comparison |
| --- | --- |
| [Jackson et al., 2005](https://arxiv.org/abs/math/0309285) | Optimal subdivision with additive segment costs supplies the last-cut recurrence. |
| [Hadjieleftheriou et al., 2002, §III.A, Theorem 1](https://hadjieleftheriou.com/papers/edbt02.pdf#page=5) | DPSplit partitions a sequence into consecutive bounding volumes with a split budget. |
| [Achakeev and Seeger, 2012, §3.1, Eq. 2](https://wcl.cs.rpi.edu/pilots/library/papers/ACM-SIGSPATIAL-GIS02/cleanpdfs/p0103_Achakeev.pdf#page=3) | Their variable-count recurrence sums bounding box areas for ordered buckets. An explicit capacity B bounds block length. Our fee limits surviving starts even when one group spans the entire input. |
| [Heckmann et al., 2002, §2.2](https://disco.cs.rptu.de/downloads/publicationfiles/HSS02-1.pdf#page=2) | For constant setup cost and unit price, peak reservation over a block gives fee plus length times maximum demand. This is the contiguous, left-aligned submodel. |
| [Silvestri and Venturini, 2010, §4.1, Eq. 2](https://iris.cnr.it/retrieve/bfb76416-5f11-4a64-92ea-f5139a81f3fe/prod_160304-doc_132583.pdf#page=5) | With a constant block descriptor, VSEncoding has the same submodel in terms of maximum bit width. The descriptor is not always constant in their general formulation. |
| [Bendre et al., §IV, Theorems 2 and 4](https://arxiv.org/pdf/1708.06712#page=7) | Their storage model includes fixed cost plus area, but recursive splits may be horizontal or vertical. Theorem 4 counts tables in an answer rather than live starts. |
| [Hanauer et al., 2024, §3](https://arxiv.org/pdf/2312.08540#page=5) | A creation charge plus area also arises in polygon covering. Their rectangles can overlap but must remain inside the target. Here overdraw is allowed and splitting a row is forbidden. |
| [Killick et al., 2012, Theorem 3.1](https://arxiv.org/pdf/1101.1438#page=9) | Since splitting does not increase summed area, PELT applies with K = 0. Its expected-time theorem has separate assumptions. |
| [Rigaill, 2015, §5.2, Property 6](https://www.numdam.org/item/JSFS_2015__156_4_180_0.pdf#page=15) | Setting the uniform-support observation to exp(width) gives a minimized loss of length times maximum width. The expected candidate bound assumes continuous i.i.d. observations and one change. The discrete construction violates these conditions. |
| [Maidstone et al., §5 and Theorem 6.1](https://arxiv.org/pdf/1409.1842#page=14) | Functional pruning removes at least the inequality-pruned candidates under their conditions. A two-sided comparison is not by itself a novelty claim. |
| [Pishchagina et al., 2024, Proposition 1, Eq. 8](https://computo-journal.org/published-202406-pishchagina-change-point/) | Candidate regions use intersections against later alternatives and exclusions from earlier ones. The row problem admits an explicit integer calculation because suffix spans are nested. |
| [Pibiri and Venturini, gain function](https://pages.di.unipi.it/rossano/assets/pdf/papers/TKDE20.pdf#page=5) | A nearby 2F threshold measures bit savings from switching encoders. It is not a count of retained indices. |
| [FOCuS, Theorem 3](https://jmlr.org/papers/volume24/21-1230/21-1230.pdf#page=13) · [DUST, Theorem 8](https://arxiv.org/pdf/2507.02467#page=14) | The former studies an expected count under distributional assumptions. The latter bounds the number of constraints for a duality result. Neither states this deterministic fee-based bound. |

## Questions a reviewer should be able to answer

1. **Which set has size 2F + 1?** Only the starts left after one-sided history tests. With F = 3 and widths 3, 2, 2, 2, 1, 1, 1, all seven survive. Starts 1, 2 and 3 always share the same span. Each successive cost difference is 3 minus the final width. Start 2 loses to 1 at smaller widths and to 3 at larger widths or ties.
2. **What counts as a future?** It must add at least one row. Exact reachability uses an integer grid with room on both sides and below. The code accepts finite coordinates. Deletion stays sound there, but the retained set can overestimate what is reachable. [Boundary regression](../tests/frontier.cpp).
3. **What is the role of ties?** Equal costs choose the later final start, applied recursively. This is why the upper width uses a minus one before integer division. Changing the tie policy changes the survivor theorem.
4. **What does the bound imply?** It controls the explicit candidate list after pruning. Parent storage is linear. A witness for every candidate proves a count for this set, not a lower bound on every exact solver or on all possible compressed representations.
5. **Does fewer mean faster?** The [original experiments](../bench/frontier.md) showed that the extra comparisons could cost more than they saved. The [follow-up study](../bench/replay.md) times a deferred implementation and a matched one-sided control on unseen replay intervals. The throughput of a network stack was never measured.
6. **What would falsify the revision?** An input where a removed old start wins a later prefix under the specified tie rule, a failed extension witness on the unrestricted grid or a survivor count above the proved bound. [Prefix tests](../tests/frontier.cpp) compare complete indices and limits. [Continuation tests](../tests/witness.cpp) use the quadratic solver to check each proposed winner.

Both the [Chinese](../paper/ordered-updates.pdf) and [English](../paper/ordered-updates-en.pdf) papers are research manuscripts. The tests and this review do not constitute independent peer review.
