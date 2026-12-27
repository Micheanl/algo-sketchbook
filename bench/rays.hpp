#pragma once

#include <sketch/rays.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>
#include <span>

namespace baseline {

inline std::optional<sketch::RayInterval> faces(const sketch::Ray& ray, const sketch::Aabb& box) {
    sketch::detail::check_ray(ray);
    sketch::detail::check_box(box);
    bool inside = true;
    for (std::size_t i = 0; i < 3; ++i) {
        if (ray.origin[i] < box.min[i] || ray.origin[i] > box.max[i]) inside = false;
    }
    double enter = inside ? 0 : std::numeric_limits<double>::infinity();
    double leave = -1;
    for (std::size_t i = 0; i < 3; ++i) {
        if (ray.direction[i] == 0) continue;
        for (double face : {box.min[i], box.max[i]}) {
            const double t = (face - ray.origin[i]) / ray.direction[i];
            if (t < 0) continue;
            bool on_face = true;
            for (std::size_t k = 0; k < 3; ++k) {
                if (k == i) continue;
                const double x = ray.origin[k] + t * ray.direction[k];
                if (x < box.min[k] || x > box.max[k]) on_face = false;
            }
            if (on_face) {
                enter = std::min(enter, t);
                leave = std::max(leave, t);
            }
        }
    }
    if (leave < 0 || !std::isfinite(enter)) return std::nullopt;
    return sketch::RayInterval{enter, leave};
}

inline std::optional<sketch::Hit> plane(const sketch::Ray& r, const sketch::Triangle3& tri) {
    using sketch::detail::difference;
    using sketch::detail::dot;
    sketch::detail::check_ray(r);
    sketch::detail::check_triangle(tri);
    const auto ab = difference(tri.b, tri.a), ac = difference(tri.c, tri.a);
    const auto normal = sketch::detail::cross(ab, ac);
    const double divisor = dot(normal, r.direction);
    if (divisor == 0) return std::nullopt;
    const double t = dot(normal, difference(tri.a, r.origin)) / divisor;
    if (t < 0 || !std::isfinite(t)) return std::nullopt;
    auto p = difference(r.origin, tri.a);
    for (std::size_t i = 0; i < 3; ++i) p[i] += t * r.direction[i];
    const double bb = dot(ab, ab), bc = dot(ab, ac), cc = dot(ac, ac);
    const double pb = dot(p, ab), pc = dot(p, ac);
    const double denominator = bb * cc - bc * bc;
    if (denominator <= 0) return std::nullopt;
    const double u = pb * cc - pc * bc, v = pc * bb - pb * bc;
    if (u < 0 || v < 0 || u + v > denominator) return std::nullopt;
    return sketch::Hit{t, u / denominator, v / denominator};
}

inline std::optional<sketch::MeshHit> scan(std::span<const sketch::Triangle3> triangles,
                                           const sketch::Ray& ray) {
    sketch::detail::check_ray(ray);
    std::optional<sketch::MeshHit> closest;
    for (std::size_t i = 0; i < triangles.size(); ++i) {
        const auto h = sketch::detail::moller_trumbore(ray, triangles[i]);
        if (h && (!closest || h->t < closest->hit.t)) closest = sketch::MeshHit{i, *h};
    }
    return closest;
}

}
