# Which triangle did the ray hit?

The [ray routines](../include/sketch/rays.hpp) use `origin + t * direction` for `t >= 0`. A ray that starts on a surface can hit at zero. The direction need not have unit length. For example, a ray from height 8 with vertical speed −2 reaches the ground at `t = 4`.

## Boxes and triangles

`intersect(ray, box)` returns the closed interval where the ray lies inside the box. Each axis restricts the same parameter. Taking the largest entry and smallest exit satisfies all three restrictions. Equality counts as contact, even for a box with zero thickness. A direction component of either +0 or −0 leaves that coordinate fixed. An origin outside the slab then rules out the whole ray.

`intersect(ray, triangle)` solves `origin + t * direction = a + u * (b - a) + v * (c - a)` with the Möller–Trumbore determinant test. The vertex weights are `(1 - u - v, u, v)`. Keeping all three nonnegative includes the edges. Either winding works. A zero determinant gives no isolated hit, which covers flat triangles of zero area and rays parallel to the plane.

Both overloads return `std::nullopt` on a miss. Inverted boxes, zero direction vectors and nonfinite components or magnitudes above 10⁷⁰ raise `std::invalid_argument`. The bound leaves room for products in the reference calculation. The entry parameter must fit a finite double. An exit beyond that range can be infinite. Nearly parallel rays and extreme scale differences can still lose precision.

## Keeping ties across subtrees

`Bvh tree(triangles)` owns a copy of its input. It partitions faces at the median centroid along the widest axis of each box. Leaves hold up to four faces. Construction takes expected O(n log n) time and O(n) storage. A query uses a logarithmic recursion stack and can visit all faces when boxes overlap.

`tree.closest(ray)` returns the least `t`, breaking exact ties by the original face index. Every triangle lies inside its node's box, so the entry time bounds the earliest hit from below. Visit the nearer child first. A second box starting exactly at the best time may still contain a smaller index.

One [regression test](../tests/rays.cpp) puts a shared edge at height zero. Starting at height 1 with vertical speed −5 gives a box entry of `0.2`. With triangle width `0.01`, the determinant calculation gives `0.19999999999999998` for both faces. A strict cutoff at the first hit skipped the second leaf and returned face 1. The traversal now allows eight machine epsilons of relative slack when pruning. The final comparison still picks face 0 using the original hit times.

## Cross-checks

The [tests](../tests/rays.cpp) compare 9,750 box queries with a six-face check and 12,500 triangle queries with a plane intersection followed by a separate barycentric solve. Another 1,000 rays query 257 triangles. The [linear scan](../bench/rays.hpp) shares the triangle routine so this comparison isolates traversal.

The [mesh benchmark](../bench/rays.cpp) uses 2,048 triangles on a 32 × 32 grid. It measures one hit, 512 hits and 512 rays that miss the root box. `build_query` constructs one tree per batch. `bvh` reuses a tree built before timing.
