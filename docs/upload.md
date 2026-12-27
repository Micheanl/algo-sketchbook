# When should two changed rows share a rectangle?

Take eight rows with left edges at zero and widths 3, 2, 2, 2, 1, 1, 1, 1. Each rectangle costs its area plus three. Separate rows cost 37. A single rectangle costs 27. The best plan starts at rows 0, 1 and 4, for a total of 22.

```cpp
#include <sketch/upload.hpp>

int main() {
    using sketch::DirtyRow;
    const DirtyRow rows[]{{0,0,3}, {1,0,2}, {2,0,2}, {3,0,2},
                          {4,0,1}, {5,0,1}, {6,0,1}, {7,0,1}};
    auto plan = sketch::plan_uploads(rows, 3);
    return plan == sketch::UploadPlan{22, {0, 1, 4}} ? 0 : 1;
}
```

The [implementation](../include/sketch/upload.hpp) groups consecutive entries in a list of `DirtyRow{y, left, right}`. The range is half-open. Rows can have gaps. A group pays for all pixels in its bounding rectangle, including any gaps. Each row belongs to one group. The result contains the cost and the starting **indices** of the groups. Equal costs prefer the later final start and continue breaking ties backwards.

Rows must have strictly increasing y and satisfy `0 <= y <= 10^9` and `0 <= left < right <= 10^9`. Invalid rows throw `std::invalid_argument`. An empty input costs zero. The fee is an unsigned 32-bit integer. The bounding boxes of any plan have disjoint vertical extents, so even a billion rows at the maximum fee fit a 64-bit unsigned total.

## The pruning rule

Write D[s] for the best cost before row s. At row j the width of the box starting at s is W(s,j). For a later start t, the older box pays at least `(y[t] − y[s]) × W(s,j)` extra area, even after appending more rows. When that covers `D[t] − D[s]`, discard s permanently. Remembering the smallest allowable width across previous comparisons takes one integer per live start.

For this one-sided rule with integer coordinates and a nonnegative integer fee F, at most 2F + 1 starts survive a row. The eight-row input above reaches seven. The proof, assumptions and counterexamples are in the [paper](../paper/ordered-updates.pdf). Recovering all groups uses O(n) predecessor storage.

The [test](../tests/upload.cpp) enumerates cut masks independently and checks the number of surviving candidates at each prefix. The [comparisons](../bench/upload.hpp) include a quadratic scan, standard PELT, a variant that accounts for gaps and a width test using just the current competitor.

## Which starts could still win?

[The second planner](../include/sketch/frontier.hpp) exposes `sketch::plan_frontier(rows, fee)` with the same return type. It first finishes the current optimum. A future rectangle can start just below the current row, so each old start must also beat this next cut. If the next real row arrives later, the comparison uses the actual gap.

For each remaining start keep the largest integer width at which it beats every later cut. Suffix intervals are nested. Equal-width intervals coincide and will always expand together. Within each such group discard a start when an earlier start already allows at least as large a width.

At F = 3 the original planner can retain seven starts and this version at most four. Both bounds are attainable. The new rule is exact for which old starts can win after some nonempty continuation on an unrestricted integer grid. On a finite canvas it may keep extras, but it still returns the correct optimal partition. The number of retained starts is not a lower bound on the memory needed by every solver.

The public planner now computes the same solution [one run at a time](../include/sketch/runs.hpp). The next genuine cut subsumes the earlier virtual cut. It can defer that comparison until the following run. A fifth slot holds the new provisional start at fee three. Only the four logical survivors are covered by the tight bound. A zero fee always returns one start per row.

A run requires equal left and right edges **and** consecutive y coordinates. At a positive fee a cut between duplicates can be moved to reduce area, remove a rectangle or choose a later tie. This rule also benefits one-sided pruning. See the [paired benchmarks](../bench/replay.md) and [prefix checks](../tests/runs.cpp).

The [state checks](../tests/frontier.cpp) compare all retained indices and width limits against a direct evaluation. [A second test](../tests/witness.cpp) constructs a different future for every retained start. See the [experiments](../bench/frontier.md), [literature review](literature.md) and [English paper](../paper/ordered-updates-en.pdf).

## Choosing a plan for changing spans

The current `plan_frontier` returns the same public result. It does not build a per-row state log. The previous run scan remains available to the tests and comparison harness.

- For up to 24 rows, a backward DP stops once the area of a suffix plus the optimal preceding cost already meets the best price. Earlier starts cannot beat the incumbent, and the incumbent has the later cut.
- [Regular motion](../include/sketch/regular.hpp) permits balanced block lengths. With fixed vertical spacing this requires constant-width translation. On consecutive rows the two edges may have different constant velocities.
- At fee three, the [short-group test](../include/sketch/certificate.hpp) tries one or two rows and checks a lower bound for all longer alternatives. A failed test triggers one [two-sided scan with relative costs](../include/sketch/relative.hpp) of the original input. No output from the trial is reused.
- At other positive fees an independent sufficient condition can certify a singleton plan. Each singleton pays the fee. Otherwise the general two-sided solver handles the complete input. In the fixed-capacity case through fee 256, equation (13) with L = 64 gives at most 95 old starts plus one provisional slot. Above that fee the list grows dynamically.
- For larger fees the [monotone scan](../include/sketch/monotone.hpp) can discard all starts before the previous optimum if the horizontal boundaries move in the same direction and the trailing edge advances strictly. Reflection covers the opposite direction.

[Changing-span results and limitations](../bench/dispatch.md) include accelerated cases, the original comparisons and the subsequent tuning runs.

## Turns and whole-frame updates

The previous winner can be used for one step when extending the winning box grows each edge by the same amount as every earlier box. A [reverse search](../include/sketch/swing.hpp) checks this condition against the full remaining span. After a reversal the previous cut may lose to an older cut again. The permanent threshold needs one extra fee. [Two short counterexamples](../tests/swing.cpp) exercise the distinction.

On long inputs with a repeated span among the first 16 records, the planner can [scan run starts backwards](../include/sketch/backward.hpp) for fees 1 to 3. Both trials have a work limit. If either gives up, the exact solver recomputes the plan from the original input. These shortcuts may allocate more heap to store prefix costs.

The [two full-frame holdouts](../bench/turn.md) report the gains and losses separately. The turning shortcut ran on the synthetic shuttle. The recordings exercised the other paths.
