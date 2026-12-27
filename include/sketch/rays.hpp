#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace sketch {

using Vec3 = std::array<double, 3>;

struct Ray {
    Vec3 origin, direction;
};

struct Triangle3 {
    Vec3 a, b, c;
};

struct Aabb {
    Vec3 min, max;
};

struct RayInterval {
    double enter, leave;
    bool operator==(const RayInterval&) const = default;
};

struct Hit {
    double t, u, v;
    bool operator==(const Hit&) const = default;
};

struct MeshHit {
    std::size_t index;
    Hit hit;
    bool operator==(const MeshHit&) const = default;
};

namespace detail {

inline void check_vector(Vec3 p) {
    for (double x : p)
        if (!(std::abs(x) <= 1e70)) throw std::invalid_argument("coordinate out of range");
}

inline void check_ray(Ray r) {
    check_vector(r.origin);
    check_vector(r.direction);
    if (r.direction == Vec3{}) throw std::invalid_argument("zero ray direction");
}

inline void check_triangle(const Triangle3& tri) {
    check_vector(tri.a);
    check_vector(tri.b);
    check_vector(tri.c);
}

inline void check_box(const Aabb& box) {
    check_vector(box.min);
    check_vector(box.max);
    for (std::size_t i = 0; i < 3; ++i)
        if (box.min[i] > box.max[i]) throw std::invalid_argument("inverted box");
}

inline Vec3 difference(Vec3 a, Vec3 b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }

inline double dot(Vec3 a, Vec3 b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }

inline Vec3 cross(Vec3 a, Vec3 b) {
    return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
}

inline std::optional<RayInterval> slabs(const Ray& r, const Aabb& box) {
    double enter = 0, leave = std::numeric_limits<double>::infinity();
    for (std::size_t i = 0; i < 3; ++i) {
        const double o = r.origin[i], d = r.direction[i];
        if (d == 0) {
            if (o < box.min[i] || o > box.max[i]) return std::nullopt;
            continue;
        }
        const auto [lo, hi] = std::minmax({(box.min[i] - o) / d, (box.max[i] - o) / d});
        enter = std::max(enter, lo);
        leave = std::min(leave, hi);
        if (enter > leave) return std::nullopt;
    }
    if (!std::isfinite(enter)) return std::nullopt;
    return RayInterval{enter, leave};
}

inline std::optional<Hit> moller_trumbore(const Ray& r, const Triangle3& tri) {
    const auto ab = difference(tri.b, tri.a), ac = difference(tri.c, tri.a);
    const auto p = cross(r.direction, ac);
    const double det = dot(ab, p);
    if (det == 0) return std::nullopt;
    const auto offset = difference(r.origin, tri.a);
    const double sign = det < 0 ? -1 : 1;
    const double area = std::abs(det);
    const double u = sign * dot(offset, p);
    if (u < 0 || u > area) return std::nullopt;
    const auto q = cross(offset, ab);
    const double v = sign * dot(r.direction, q);
    if (v < 0 || u + v > area) return std::nullopt;
    const double t = dot(ac, q) / det;
    if (t < 0 || !std::isfinite(t)) return std::nullopt;
    return Hit{t, u / area, v / area};
}

}

[[nodiscard]] inline std::optional<RayInterval> intersect(const Ray& r, const Aabb& box) {
    detail::check_ray(r);
    detail::check_box(box);
    return detail::slabs(r, box);
}

[[nodiscard]] inline std::optional<Hit> intersect(const Ray& r, const Triangle3& tri) {
    detail::check_ray(r);
    detail::check_triangle(tri);
    return detail::moller_trumbore(r, tri);
}

class Bvh {
    struct Face {
        Triangle3 tri;
        std::size_t index;
    };

    struct Node {
        Aabb box;
        std::size_t offset, count;
    };

    std::vector<Face> faces_;
    std::vector<Node> nodes_;

    std::size_t build(std::size_t first, std::size_t count) {
        auto faces = std::span{faces_}.subspan(first, count);
        Aabb box{faces[0].tri.a, faces[0].tri.a};
        for (const auto& face : faces) {
            for (auto p : {face.tri.a, face.tri.b, face.tri.c}) {
                for (std::size_t i = 0; i < 3; ++i) {
                    box.min[i] = std::min(box.min[i], p[i]);
                    box.max[i] = std::max(box.max[i], p[i]);
                }
            }
        }
        const auto id = nodes_.size();
        nodes_.push_back({box, first, count});
        if (count <= 4) return id;

        const auto size = detail::difference(box.max, box.min);
        const auto axis = static_cast<std::size_t>(std::ranges::max_element(size) - size.begin());
        const auto half = count / 2;
        auto middle = faces.begin() + static_cast<std::ptrdiff_t>(half);
        std::ranges::nth_element(faces, middle, {}, [axis](const Face& face) {
            const auto& t = face.tri;
            return t.a[axis] + t.b[axis] + t.c[axis];
        });
        build(first, half);
        const auto right = build(first + half, count - half);
        nodes_[id] = {box, right, 0};
        return id;
    }

  public:
    explicit Bvh(std::span<const Triangle3> triangles) {
        faces_.reserve(triangles.size());
        for (const auto& tri : triangles) {
            detail::check_triangle(tri);
            faces_.push_back({tri, faces_.size()});
        }
        if (!faces_.empty()) {
            nodes_.reserve(faces_.size());
            build(0, faces_.size());
        }
    }

    [[nodiscard]] std::optional<MeshHit> closest(const Ray& r) const {
        detail::check_ray(r);
        if (nodes_.empty() || !detail::slabs(r, nodes_[0].box)) return std::nullopt;
        std::optional<MeshHit> best;
        auto visit = [&](this auto&& self, std::size_t id, double enter) -> void {
            // 盒子和三角形各算一次 t，末几位可能对不上。
            constexpr double slack = 1 + 8 * std::numeric_limits<double>::epsilon();
            if (best && enter > best->hit.t * slack) return;
            const auto& node = nodes_[id];
            if (node.count) {
                for (const auto& face : std::span{faces_}.subspan(node.offset, node.count)) {
                    const auto h = detail::moller_trumbore(r, face.tri);
                    if (h && (!best || h->t < best->hit.t ||
                              (h->t == best->hit.t && face.index < best->index)))
                        best = MeshHit{face.index, *h};
                }
                return;
            }
            // 左子树紧跟在父节点后面，右子树的起点要单独记。
            auto left = id + 1, right = node.offset;
            auto a = detail::slabs(r, nodes_[left].box), b = detail::slabs(r, nodes_[right].box);
            if (a && b && a->enter > b->enter) {
                std::swap(left, right);
                std::swap(a, b);
            }
            if (a) self(left, a->enter);
            if (b) self(right, b->enter);
        };
        visit(0, 0);
        return best;
    }
};

}
