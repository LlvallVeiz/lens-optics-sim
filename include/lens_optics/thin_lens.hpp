#pragma once

#include <string>

namespace lens_optics {

struct ThinLensResult {
    double focal_length_mm;
    double object_distance_mm;
    double image_distance_mm;  // +inf when the image is at infinity
    double magnification;      // m = -di / do (undefined/inf at infinity)
    bool image_at_infinity;
    bool real_image;           // di > 0
    bool inverted;             // m < 0
    std::string image_type;    // "real", "virtual", or "at_infinity"
};

// Thin-lens equation: 1/f = 1/do + 1/di  =>  di = f*do / (do - f).
// Throws std::invalid_argument for f == 0 or do <= 0.
ThinLensResult thin_lens(double focal_length_mm, double object_distance_mm);

}  // namespace lens_optics
