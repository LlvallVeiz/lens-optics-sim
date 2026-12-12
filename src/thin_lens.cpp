#include "lens_optics/thin_lens.hpp"

#include <cmath>
#include <limits>

#include "lens_optics/types.hpp"

namespace lens_optics {

ThinLensResult thin_lens(double focal_length_mm, double object_distance_mm) {
    require_nonzero(focal_length_mm, "focal length f");
    require_positive(object_distance_mm, "object distance do");

    ThinLensResult result{};
    result.focal_length_mm = focal_length_mm;
    result.object_distance_mm = object_distance_mm;

    const double denominator = object_distance_mm - focal_length_mm;
    if (std::abs(denominator) < kEpsilon) {
        // Object in the focal plane: outgoing rays are parallel.
        result.image_distance_mm = std::numeric_limits<double>::infinity();
        result.magnification = std::numeric_limits<double>::infinity();
        result.image_at_infinity = true;
        result.real_image = false;
        result.inverted = false;
        result.image_type = "at_infinity";
        return result;
    }

    result.image_distance_mm = focal_length_mm * object_distance_mm / denominator;
    result.magnification = -result.image_distance_mm / object_distance_mm;
    result.image_at_infinity = false;
    result.real_image = result.image_distance_mm > 0.0;
    result.inverted = result.magnification < 0.0;
    result.image_type = result.real_image ? "real" : "virtual";
    return result;
}

}  // namespace lens_optics
