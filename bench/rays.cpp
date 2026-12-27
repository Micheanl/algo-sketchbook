#include "measure.hpp"
#include "rays.hpp"
#include "../tests/check.hpp"

#include <random>
#include <span>
#include <vector>

namespace {

using namespace sketch;

void primitives(std::mt19937& rng) {
    constexpr Aabb box{{0, 0, 0}, {32, 32, 16}};
    constexpr Triangle3 triangle{{0, 0, 0}, {32, 0, 0}, {0, 32, 0}};
    auto position = [&] { return static_cast<double>(rng() % 48) - 8; };
    auto slope = [&] { return static_cast<double>(rng() % 3) - 1; };
    std::vector<Ray> rays;
    for (int i = 0; i < 4096; ++i) {
        Ray ray{{position(), position(), 32}, {slope(), slope(), -4}};
        CHECK(baseline::faces(ray, box) == intersect(ray, box));
        CHECK(baseline::plane(ray, triangle) == intersect(ray, triangle));
        rays.push_back(ray);
    }
    auto batch = [&](auto test) {
        for (const auto& r : rays) keep(test(r));
    };
    measure("ray_box",
            {{"faces", [&] { batch([&](const Ray& r) { return baseline::faces(r, box); }); }},
             {"slabs", [&] { batch([&](const Ray& r) { return intersect(r, box); }); }}});
    measure("ray_triangle",
            {{"plane", [&] { batch([&](const Ray& r) { return baseline::plane(r, triangle); }); }},
             {"moller", [&] { batch([&](const Ray& r) { return intersect(r, triangle); }); }}});
}

std::vector<Triangle3> terrain() {
    std::vector<Triangle3> triangles;
    auto vertex = [](double x, double y) -> Vec3 { return {x, y, (x - 16) * (y - 16) / 64}; };
    for (double x = 0; x < 32; ++x) {
        for (double y = 0; y < 32; ++y) {
            const auto a = vertex(x, y), b = vertex(x + 1, y);
            const auto c = vertex(x + 1, y + 1), d = vertex(x, y + 1);
            triangles.push_back({a, b, c});
            triangles.push_back({a, c, d});
        }
    }
    return triangles;
}

}

void measure_rays() {
    std::mt19937 rng(27);
    primitives(rng);
    const auto mesh = terrain();
    const Bvh tree(mesh);
    auto compare = [&](auto name, std::span<const Ray> rays, bool hits) {
        for (const auto& r : rays) {
            const auto expected = baseline::scan(mesh, r);
            CHECK(expected.has_value() == hits);
            CHECK(expected == tree.closest(r));
        }
        auto query = [&](const Bvh& bvh) {
            for (const auto& r : rays) keep(bvh.closest(r));
        };
        measure(name, {{"linear",
                        [&] {
                            for (const auto& r : rays) keep(baseline::scan(mesh, r));
                        }},
                       {"build_query", [&] { query(Bvh(mesh)); }},
                       {"bvh", [&] { query(tree); }}});
    };

    std::vector<Ray> rays;
    auto location = [&] { return (static_cast<double>(rng() % 512) + 0.5) / 16; };
    for (int i = 0; i < 512; ++i) rays.push_back({{location(), location(), 10}, {0, 0, -1}});
    compare("mesh_one", std::span{rays}.first(1), true);
    compare("mesh_batch", rays, true);
    for (auto& r : rays) r.origin[0] += 32;
    compare("mesh_miss", rays, false);
}
