#pragma once

#include "raster.hpp"

#include <algorithm>
#include <cstdint>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace sketch {

struct Diameter {
    Pixel a, b;
    std::int64_t squared;
    bool operator==(const Diameter&) const = default;
};

class ConvexHull {
    std::vector<Pixel> vertices_;

    static auto key(Pixel p) { return std::pair{p.x, p.y}; }

    static void validate(Pixel p) {
        constexpr int limit = 1'000'000'000;
        if (p.x < -limit || p.x > limit || p.y < -limit || p.y > limit)
            throw std::out_of_range("hull coordinate outside [-10^9, 10^9]");
    }

    static std::int64_t turn(Pixel a, Pixel b, Pixel c) {
        return (std::int64_t{b.x} - a.x) * (c.y - a.y) - (std::int64_t{b.y} - a.y) * (c.x - a.x);
    }

    static std::int64_t distance2(Pixel a, Pixel b) {
        const auto x = std::int64_t{a.x} - b.x, y = std::int64_t{a.y} - b.y;
        return x * x + y * y;
    }

  public:
    explicit ConvexHull(std::span<const Pixel> points) {
        for (auto p : points) validate(p);
        std::vector<Pixel> sorted(points.begin(), points.end());
        std::ranges::sort(sorted, {}, key);
        sorted.erase(std::ranges::unique(sorted).begin(), sorted.end());
        if (sorted.size() <= 2) {
            vertices_ = std::move(sorted);
            return;
        }

        auto& v = vertices_;
        auto append = [&](Pixel p, std::size_t start) {
            while (v.size() >= start + 2 && turn(v[v.size() - 2], v.back(), p) <= 0) v.pop_back();
            v.push_back(p);
        };
        for (auto p : sorted) append(p, 0);
        const auto right = v.size() - 1;
        for (auto i = sorted.size() - 1; i > 0; --i) append(sorted[i - 1], right);
        v.pop_back();
    }

    std::span<const Pixel> vertices() const { return vertices_; }

    bool contains(Pixel p) const {
        validate(p);
        const auto& v = vertices_;
        if (v.empty()) return false;
        if (v.size() == 1) return p == v.front();
        if (v.size() == 2)
            return turn(v[0], v[1], p) == 0 && key(v[0]) <= key(p) && key(p) <= key(v[1]);

        std::size_t lo = 1, hi = v.size() - 1;
        if (turn(v[0], v[lo], p) < 0 || turn(v[0], v[hi], p) > 0) return false;
        while (hi - lo > 1) {
            const auto mid = (lo + hi) / 2;
            if (turn(v[0], v[mid], p) >= 0)
                lo = mid;
            else
                hi = mid;
        }
        return turn(v[lo], v[hi], p) >= 0;
    }

    std::optional<Diameter> farthest_pair() const {
        const auto& v = vertices_;
        if (v.empty()) return std::nullopt;
        if (v.size() <= 2) return Diameter{v.front(), v.back(), distance2(v.front(), v.back())};
        Diameter best{v[0], v[0], 0};
        auto consider = [&](Pixel a, Pixel b) {
            const auto d = distance2(a, b);
            if (d < best.squared) return;
            if (key(a) > key(b)) std::swap(a, b);
            if (d > best.squared || std::pair{key(a), key(b)} < std::pair{key(best.a), key(best.b)})
                best = {a, b, d};
        };
        auto next = [&](std::size_t i) { return i + 1 == v.size() ? 0 : i + 1; };
        std::size_t opposite = 1;
        for (std::size_t i = 0; i < v.size(); ++i) {
            const auto a = v[i], b = v[next(i)];
            auto height = [&](std::size_t j) { return turn(a, b, v[j]); };
            while (height(next(opposite)) > height(opposite)) opposite = next(opposite);
            consider(a, v[opposite]);
            consider(b, v[opposite]);
            // 对面也是一条平行边时，两个端点都要试。
            if (height(next(opposite)) == height(opposite)) {
                consider(a, v[next(opposite)]);
                consider(b, v[next(opposite)]);
            }
        }
        return best;
    }
};

}
