#pragma once

#include <sketch/route.hpp>

namespace baseline {

inline auto route(sketch::Grid rows, sketch::Pixel start, sketch::Pixel goal,
                  sketch::Penalty fee = {}) {
    return sketch::detail::search(rows, start, goal, fee, false, 4);
}

inline auto two_axes(sketch::Grid rows, sketch::Pixel start, sketch::Pixel goal,
                     sketch::Penalty fee = {}) {
    return sketch::detail::search(rows, start, goal, fee, false, 2);
}

}
