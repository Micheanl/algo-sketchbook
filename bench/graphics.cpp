#include "measure.hpp"

void measure_hull();
void measure_rays();
void measure_distance();
void measure_image();
void measure_ridge();
void measure_upload();

int main() {
    header();
    measure_hull();
    measure_rays();
    measure_distance();
    measure_image();
    measure_ridge();
    measure_upload();
}
