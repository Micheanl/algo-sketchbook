# Three questions about a point cloud

[ConvexHull](../include/sketch/hull.hpp) builds the boundary once. Both queries reuse it.

```cpp
#include <sketch/hull.hpp>

int main() {
    const sketch::Pixel points[]{{0, 0}, {4, 0}, {4, 4}, {0, 4}, {1, 1}};
    const sketch::ConvexHull hull(points);
    const auto diameter = hull.farthest_pair();
    return diameter && diameter->squared == 32 && hull.contains({4, 3}) ? 0 : 1;
}
```

Coordinates must lie in [−10⁹, 10⁹] on both axes. Construction and queries throw
`std::out_of_range` outside this interval. Each coordinate difference fits in a signed
32-bit integer. Both the cross product and squared distance fit in 64 bits, with
magnitude at most 8 × 10¹⁸.

## Which points belong on the boundary?

`vertices()` borrows the hull's storage. It starts at the smallest `(x, y)` and runs
counterclockwise in Cartesian coordinates, without repeating the first point.
Duplicates and intermediate points on straight edges disappear. Collinear input
leaves just the two extremes. Empty and single-point sets keep their size.

Andrew's algorithm scans the sorted points in both directions. When three consecutive
points fail to turn left, the middle one lies on or above the new lower edge and
can leave the lower chain. The reverse scan handles the upper chain. Each point
enters and leaves each chain at most once. Sorting dominates at O(n log n).

## Which two points are farthest apart?

`farthest_pair()` returns `Diameter{a, b, squared}`. Both endpoints are in lexicographic
order. Equal distances favor the smallest pair, so the square above picks
`(0, 0)–(4, 4)` with squared distance 32. A lone point pairs with itself.
An empty hull returns `std::nullopt`.

Project onto the line through a farthest pair. Neither endpoint can have a point
beyond it, since that would give a longer distance. Thus two parallel supporting
lines touch the pair. Rotate them until one touches an edge. For that edge, the
other contact maximizes the signed triangle area. As edges advance in order, the
opposite contact moves only forward. Rotating calipers check both ends of a tied
supporting edge and take O(h) time for h hull vertices.

## Is a point inside?

`contains(p)` includes edges and vertices. A segment includes exactly the collinear
points between its ends. A single point contains only itself. An empty hull contains
nothing.

Rays from the first vertex to the others are ordered by angle. Two orientation
checks reject points outside the outer rays. Binary search finds the pair of
neighboring rays around the query in O(log h) time. The last edge test matters.
In the square above, `(5, 0)` lies on the same ray as `(4, 0)` but beyond the right edge.

[Tests](../tests/hull.cpp) check all 512 subsets of a 3×3 lattice at 49 query points
each, then 500 seeded clouds. The [references](../bench/hull.hpp) use gift wrapping,
all pairs of original points and a scan of all boundary edges. The
[benchmarks](../bench/hull.cpp) time construction separately and give both diameter
methods the same hull vertices.
