#include "lens_optics/lensmaker.hpp"

#include <cmath>
#include <limits>
#include <stdexcept>

#include "lens_optics/types.hpp"

namespace lens_optics {

namespace {
// 1/R, treating an infinite radius as a flat surface (contributes 0).
double inverse_radius(double radius_mm, const char* name) {
    if (std::isinf(radius_mm)) {
        return 0.0;
    }
    require_nonzero(radius_mm, name);
    return 1.0 / radius_mm;
}
}  // namespace

double lensmaker_focal_length(double refractive_index, double radius1_mm,
                              double radius2_mm, double thickness_mm) {
    require_positive(refractive_index, "refractive index n");
    require_finite(thickness_mm, "thickness d");
    if (thickness_mm < 0.0) {
        throw std::invalid_argument("thickness d must be >= 0");
    }

    const double inv_r1 = inverse_radius(radius1_mm, "radius R1");
    const double inv_r2 = inverse_radius(radius2_mm, "radius R2");

    double bracket = inv_r1 - inv_r2;
    if (thickness_mm > 0.0 && std::isfinite(radius1_mm) && std::isfinite(radius2_mm)) {
        bracket += (refractive_index - 1.0) * thickness_mm /
                   (refractive_index * radius1_mm * radius2_mm);
    }

    const double power = (refractive_index - 1.0) * bracket;  // 1/f, per mm
    if (std::abs(power) < kEpsilon) {
        return std::numeric_limits<double>::infinity();  // flat plate: no power
    }
    return 1.0 / power;
}

}  // namespace lens_optics
