#include "frames.hpp"
#include "measure.hpp"
#include "../tests/check.hpp"

void measure_upload() {
    frames([](std::string_view name, const auto& rows, auto fee) {
        const auto reference = baseline::quadratic(rows, fee);
        CHECK(reference == baseline::pelt(rows, fee));
        CHECK(reference == baseline::gap_aware(rows, fee));
        CHECK(reference == baseline::latest(rows, fee));
        CHECK(reference == sketch::plan_uploads(rows, fee));
        measure(name, {{"quadratic", [&] { keep(baseline::quadratic(rows, fee)); }},
                       {"pelt", [&] { keep(baseline::pelt(rows, fee)); }},
                       {"gap_aware", [&] { keep(baseline::gap_aware(rows, fee)); }},
                       {"latest", [&] { keep(baseline::latest(rows, fee)); }},
                       {"history", [&] { keep(sketch::plan_uploads(rows, fee)); }}});
    });
}
