# A blur and a crop

[`GrayImage`](../include/sketch/image.hpp) borrows a contiguous, row-major array of 8-bit values. Keep the data alive while using the view. The dimensions must be positive, match the data and hold at most 2³² − 1 pixels. These routines target 64-bit builds.

## Box blur

`box_blur(image, radius)` clips the square at the image boundary and rounds the mean to the nearest byte, with ties rounded up. The average of 0 and 255 is 128. Dividing by the nominal window area would darken the borders.

Keep the sum of the visible rows for each column. On moving down, only the entering and leaving rows change. Apply the same update horizontally to the column sums. Every pixel enters and leaves a column sum at most once. The filter takes O(width × height) time and O(width) extra storage beyond the output. The [other implementations](../bench/image.hpp) rescan each window or use a summed-area table.

## Keeping the subject away from the frame

`best_crop(image, w, h, border_fee)` interprets brightness as importance. It returns the top-left corner and score of a fixed-size crop. The default penalty is two. Ties go to the earliest row and then the leftmost column.

```text
score = sum inside the crop − border_fee × sum on its one-pixel rim
```

A bright spot in the middle of a 5×3 image fits in three different 3×3 windows. Maximizing brightness alone picks the first one, with the spot against its right edge. Charging for the rim selects the middle window.

A summed-area table answers each box sum with four lookups by inclusion and exclusion. Subtract the inner box from the whole box to count each corner once. A crop narrower or shorter than three pixels has no interior. Both time and storage are O(image area). The score can be negative. An empty or oversized crop raises `std::invalid_argument`.

[Tests](../tests/image.cpp) compare all 512 binary 3×3 images and 72 seeded rectangular images against direct loops. They check every fitting crop size at four fees and five blur radii including `SIZE_MAX`.
