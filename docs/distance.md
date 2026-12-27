# Where can a round brush fit?

On a blank 5×5 canvas the center pixel is three steps from the nearest pixel outside. A brush of radius 2 fits. A radius of 3 would paint off the canvas. Restricting the center to a one-pixel window leaves both answers unchanged.

[`place_stamp(mask, first, last, anchor)`](../include/sketch/distance.hpp) chooses a free center in `[first.x, last.x) × [first.y, last.y)`. It maximizes the **squared distance** to the closest forbidden pixel center, counting every `#` and every pixel outside the canvas. Ties go to the center nearest the anchor in Euclidean distance, then the smallest y and x. The anchor can be anywhere, including outside the canvas.

The result is a `Stamp` with `center` and `clearance2`. A disk that paints all pixels at distance at most `r` fits exactly when `r² < clearance2`. An empty window or a window with no free pixel returns `std::nullopt`.

## How the distances are computed

`squared_distances(mask)` returns one signed 64-bit value per pixel in row order. It counts only blockers on the canvas. With no blockers all values are `no_blocker`. The brush adds the outside pixels by taking the minimum with the square of `min(x + 1, width − x, y + 1, height − y)`.

Two horizontal scans find the nearest blocker in each row. Fix a column and let `d[i]` be its squared horizontal distance in row `i`. That row contributes `d[i] + (y − i)²` at height `y`. Skip rows without blockers. For two rows `i < j`, row `j` catches up at the first integer

```text
ceil((d[j] − d[i] + j² − i²) / (2(j − i)))
```

The difference between the two costs is linear in y. Once the later row wins, it stays ahead. Keep the winning rows and their first positions in a stack. If a new row catches the last one before or at its first position, discard that last row. Each row enters and leaves at most once per column. A forward scan reads the resulting lower envelope. Both functions take O(width × height) time with one distance field and O(height) extra storage.

Rounding matters. In a column with blockers at rows 0 and 3, the switch is at 1.5. Truncating to 1 would give row 1 a squared distance of 4 instead of 1.

## Limits and checks

Empty or ragged masks, masks over 500 million cells, and inverted or out-of-bounds windows raise `std::invalid_argument`. Any character other than `#` is free. With 32-bit coordinates each squared anchor offset fits a signed 64-bit integer. Their sum uses an unsigned 64-bit integer.

[Tests](../tests/distance.cpp) compare all 512 binary 3×3 masks, all 36 nonempty windows and three anchors against a [direct scan](../bench/distance.hpp). The scan adds a one-pixel frame of blockers for brush placement. Another 200 rectangular masks check transposition and placement. Long rows and columns exercise squared distances over 2³².
