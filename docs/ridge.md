# Following a bright ridge

[bright_ridge](../include/sketch/ridge.hpp) picks one column per row of a grayscale
image. Between consecutive rows the column can change by at most `radius`, capped at
the width minus one. Each pixel contributes its brightness. Each column of sideways
movement costs `move_fee`, an unsigned 16-bit value.

The result holds the total `score` and the zero-based `columns` from top to bottom.
Ties prefer the smaller final column, then the smaller preceding column, and so on
back to the first row.

## Why skip the brightest starting pixel?

```text
9 5 0
0 1 9
0 1 9
```

With radius 1 and fee 1, starting at the first 9 makes the next 9 unreachable.
The best path from there scores 17. Starting at 5 gives columns `[1, 2, 2]`
and scores `5 + 9 + 9 − 1 = 22`. With radius 2, the path `[0, 2, 2]` scores 25.

## Two sliding maxima per row

Let `prev[t]` be the best score ending in column t of the previous row. Every
path to x must come from some t within the radius. Once t is fixed, the cost
of this move is independent of all earlier choices. The first row simply stores
its pixel values. Later rows add the pixel at x to the larger of two values.

```text
from the left   max(prev[t] + fee × t) − fee × x    x − radius ≤ t ≤ x
from the right  max(prev[t] − fee × t) + fee × x    x ≤ t ≤ x + radius
```

Scanning from the right counts columns from the right edge, so the implementation
uses the same arithmetic for both passes. A monotone queue holds candidates in
descending score order. A better new entry makes weaker ones at the back useless
because it expires later. Equal values keep the earlier entry on the left-to-right
pass and the newer entry on the reverse pass. A tie between passes goes to the left.

Each candidate enters and leaves at most once per pass. The time is O(width × height)
for any radius. Two score rows and the queue need O(width) space. Reconstructing the
path uses one 32-bit predecessor per pixel after the first row. The image size limit
of 2³² − 1 pixels keeps both brightness sums and shifted scores within signed 64 bits.

[Tests](../tests/ridge.cpp) enumerate all 27 paths on every 3×3 image over `{0, 2}`
at four radii and four fees. They also compare complete paths and scores on 500
seeded images against a [direct scan](../bench/ridge.hpp) of each predecessor window.
The [benchmarks](../bench/ridge.cpp) include narrow and wide windows on the same image
as well as a flat image where every path ties.
