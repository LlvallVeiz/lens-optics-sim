#include "lens_optics/system.hpp"

#include <cmath>
#include <limits>

#include "lens_optics/types.hpp"

namespace lens_optics {

namespace {
// di and m for a possibly virtual object (do may be negative here, unlike
// the public thin_lens() which requires a real object).
bool image_for(double focal_mm, double object_mm, double& image_mm, double& magnification) {
    const double denominator = object_mm - focal_mm;
    if (std::abs(denominator) < kEpsilon || std::abs(object_mm) < kEpsilon) {
        return false;  // image at infinity (or object in the lens plane)
    }
    image_mm = focal_mm * object_mm / denominator;
    magnification = -image_mm / object_mm;
    return true;
}
}  // namespace

TwoLensResult two_lens_system(double focal1_mm, double focal2_mm,
                              double separation_mm, double object_distance_mm) {
    require_nonzero(focal2_mm, "focal length f2");
    require_positive(separation_mm, "lens separation");

    TwoLensResult result{};
    result.first = thin_lens(focal1_mm, object_distance_mm);  // validates f1, do
    result.magnification_1 = result.first.magnification;

    if (result.first.image_at_infinity) {
        // Parallel rays reach lens 2: object at infinity for lens 2,
        // so the final image sits in lens 2's focal plane.
        result.object_distance_2_mm = std::numeric_limits<double>::infinity();
        result.image_distance_2_mm = focal2_mm;
        result.magnification_2 = 0.0;
        result.total_magnification = 0.0;
        result.image_at_infinity = false;
        return result;
    }

    result.object_distance_2_mm = separation_mm - result.first.image_distance_mm;
    double image2 = 0.0;
    double magnification2 = 0.0;
    if (!image_for(focal2_mm, result.object_distance_2_mm, image2, magnification2)) {
        result.image_distance_2_mm = std::numeric_limits<double>::infinity();
        result.magnification_2 = std::numeric_limits<double>::infinity();
        result.total_magnification = std::numeric_limits<double>::infinity();
        result.image_at_infinity = true;
        return result;
    }
    result.image_distance_2_mm = image2;
    result.magnification_2 = magnification2;
    result.total_magnification = result.magnification_1 * magnification2;
    result.image_at_infinity = false;
    return result;
}

AbcdMatrix abcd_translation(double distance_mm) {
    require_finite(distance_mm, "translation distance");
    return {1.0, distance_mm, 0.0, 1.0};
}

AbcdMatrix abcd_thin_lens(double focal_length_mm) {
    require_nonzero(focal_length_mm, "focal length f");
    return {1.0, 0.0, -1.0 / focal_length_mm, 1.0};
}

AbcdMatrix abcd_multiply(const AbcdMatrix& left, const AbcdMatrix& right) {
    return {left.a * right.a + left.b * right.c,
            left.a * right.b + left.b * right.d,
            left.c * right.a + left.d * right.c,
            left.c * right.b + left.d * right.d};
}

AbcdMatrix abcd_two_lens(double focal1_mm, double focal2_mm, double separation_mm) {
    return abcd_multiply(abcd_thin_lens(focal2_mm),
                         abcd_multiply(abcd_translation(separation_mm),
                                       abcd_thin_lens(focal1_mm)));
}

double effective_focal_length(const AbcdMatrix& matrix) {
    if (std::abs(matrix.c) < kEpsilon) {
        return std::numeric_limits<double>::infinity();  // afocal system
    }
    return -1.0 / matrix.c;
}

}  // namespace lens_optics
