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

With integer coordinates and fee F, at most 2F + 1 starts survive a row. The eight-row input above reaches seven. The proof, assumptions and counterexamples are in the [paper](../paper/ordered-updates.pdf). Recovering all groups uses O(n) predecessor storage.

The [test](../tests/upload.cpp) enumerates cut masks independently and checks the number of surviving candidates at each prefix. The [comparisons](../bench/upload.hpp) include a quadratic scan, standard PELT, a variant that accounts for gaps and a width test using just the current competitor.
