#include <sketch/rays.hpp>

#include "../bench/rays.hpp"
#include "check.hpp"

#include <cmath>
#include <limits>
#include <random>
#include <stdexcept>
#include <vector>

namespace {

using namespace sketch;

void invalid(auto action) {
    try {
        action();
        CHECK(false);
    } catch (const std::invalid_argument&) {
    }
}

void boxes() {
    constexpr Aabb cube{{-1, -1, -1}, {1, 1, 1}};
    constexpr Aabb wall{{-1, 0, -1}, {1, 0, 1}};
    constexpr Aabb point{{1, 1, 1}, {1, 1, 1}};
    CHECK(intersect({{1, 3, 0}, {-0., -2, 0}}, cube) == RayInterval{1, 2});
    CHECK(!intersect({{2, 3, 0}, {-0., -2, 0}}, cube));
    CHECK(intersect({{0, 3, 0}, {0, -1, 0}}, wall) == RayInterval{3, 3});
    CHECK(intersect({{1, 1, 1}, {0, 0, 1}}, cube) == RayInterval{0, 0});
    CHECK(intersect({{0, 0, 0}, {1, -2, 3}}, cube) == RayInterval{0, 1. / 3});
    CHECK(!intersect({{0, 0, 3}, {0, 0, 1}}, cube));
    const Ray slow{{0, 0, 3}, {0, 0, -std::numeric_limits<double>::denorm_min()}};
    CHECK(!intersect(slow, cube));
    CHECK(!baseline::faces(slow, cube));

    for (const auto& box : {cube, wall, point}) {
        for (int i = 0; i < 125; ++i) {
            const Vec3 origin{i % 5 - 2., i / 5 % 5 - 2., i / 25 - 2.};
            for (int j = 0; j < 27; ++j) {
                const Vec3 direction{j % 3 - 1., j / 3 % 3 - 1., j / 9 - 1.};
                if (direction == Vec3{}) continue;
                const Ray r{origin, direction};
                CHECK(intersect(r, box) == baseline::faces(r, box));
            }
        }
    }
    invalid([&] { (void)intersect({{}, {}}, cube); });
    invalid([] { (void)intersect({{}, {0, 0, 1}}, Aabb{{0, 0, 1}, {1, 1, 0}}); });
}

Vec3 random_point(std::mt19937& rng) {
    auto value = [&] { return static_cast<double>(rng() % 17) - 8; };
    return {value(), value(), value()};
}

void triangles() {
    constexpr Triangle3 face{{0, 0, 0}, {4, 0, 0}, {0, 4, 0}};
    constexpr Ray down{{1, 2, 8}, {0, 0, -2}};
    CHECK(intersect(down, face) == Hit{4, 0.25, 0.5});
    CHECK(intersect(down, Triangle3{face.a, face.c, face.b}) == Hit{4, 0.5, 0.25});
    CHECK(intersect({{2, 2, 2}, {0, 0, -1}}, face) == Hit{2, 0.5, 0.5});
    CHECK(intersect({{0, 0, 0}, {0, 0, 1}}, face) == Hit{0, 0, 0});
    CHECK(!intersect({{3, 3, 1}, {0, 0, -1}}, face));
    CHECK(!intersect({{1, 2, 8}, {0, 0, 2}}, face));
    CHECK(!intersect({{0, 0, 0}, {1, 0, 0}}, face));
    CHECK(!intersect(down, Triangle3{{0, 0, 0}, {1, 2, 0}, {2, 4, 0}}));
    constexpr Triangle3 tiny{{0, 0, 0}, {1e-9, 0, 0}, {0, 1e-9, 0}};
    CHECK(intersect({{0, 0, 1}, {0, 0, -1}}, tiny) == Hit{1, 0, 0});

    std::mt19937 rng(120);
    for (int i = 0; i < 500; ++i) {
        const Triangle3 tri{random_point(rng), random_point(rng), random_point(rng)};
        auto direction = random_point(rng);
        if (direction == Vec3{}) direction[1] = 1;
        for (double u : {-0.25, 0., 0.25, 0.5, 1.}) {
            for (double v : {-0.25, 0., 0.25, 0.5, 1.}) {
                Vec3 origin;
                for (std::size_t k = 0; k < 3; ++k)
                    origin[k] = (1 - u - v) * tri.a[k] + u * tri.b[k] + v * tri.c[k] - 3 * direction[k];
                const Ray ray{origin, direction};
                const auto actual = intersect(ray, tri);
                CHECK(actual == baseline::plane(ray, tri));
                if (actual) CHECK(*actual == Hit{3, u, v});
            }
        }
    }

    invalid([&] { (void)intersect({{}, {0, 0, std::numeric_limits<double>::infinity()}}, face); });
    invalid([&] { (void)intersect(down, Triangle3{{}, {}, {0, std::nan(""), 0}}); });
}

void meshes() {
    constexpr Ray ray{{0, 0.25, 1}, {-0., 0, -1}};
    CHECK(!Bvh({}).closest(ray));
    auto face = [](double x, double w, double z) {
        return Triangle3{{x, 0, z}, {x + w, 0, z}, {x, 1, z}};
    };
    std::vector<Triangle3> split{face(0, 1, 0),  face(0, -1, 0), face(-4, 1, 0),
                                 face(-2, 1, 0), face(2, 1, 0),  face(4, 1, 0)};
    const Bvh tree(split);
    CHECK(tree.closest({{0, 0.25, 0}, {0, 0, -1}}) == MeshHit{0, {0, 0, 0.25}});
    split[0] = face(0, 0.01, 0);
    split[1] = face(0, -0.01, 0);
    const Ray fast{{0, 0.25, 1}, {0, 0, -5}};
    CHECK(Bvh(split).closest(fast) == baseline::scan(split, fast));
    split.clear();
    CHECK(tree.closest(ray) == MeshHit{0, {1, 0, 0.25}});

    std::vector<Triangle3> stack(19, face(0, 1, 0));
    CHECK(Bvh(stack).closest(ray) == MeshHit{0, {1, 0, 0.25}});
    stack.push_back(face(0, 1, 0.5));
    stack.push_back(face(0, 0, 0.75));
    CHECK(Bvh(stack).closest(ray) == MeshHit{19, {0.5, 0, 0.25}});
    invalid([&] { (void)tree.closest({{}, {}}); });
    invalid([&] {
        stack.back().a[1] = std::numeric_limits<double>::quiet_NaN();
        (void)Bvh(stack);
    });

    std::mt19937 rng(73);
    std::vector<Triangle3> soup;
    for (int i = 0; i < 257; ++i) {
        soup.push_back({random_point(rng), random_point(rng), random_point(rng)});
    }
    const Bvh random_tree(soup);
    for (int i = 0; i < 1000; ++i) {
        Ray r{random_point(rng), random_point(rng)};
        if (r.direction == Vec3{}) r.direction[2] = 1;
        CHECK(random_tree.closest(r) == baseline::scan(soup, r));
    }
}

}

int main() {
    boxes();
    triangles();
    meshes();
}
