#include "lens_optics/refraction.hpp"

#include <cmath>
#include <limits>
#include <stdexcept>

#include "lens_optics/types.hpp"

namespace lens_optics {

SnellResult snell(double n1, double n2, double incident_angle_deg) {
    require_positive(n1, "refractive index n1");
    require_positive(n2, "refractive index n2");
    require_finite(incident_angle_deg, "incident angle");
    if (incident_angle_deg < 0.0 || incident_angle_deg >= 90.0) {
        throw std::invalid_argument("incident angle must be in [0, 90) degrees");
    }

    SnellResult result{};
    result.incident_angle_deg = incident_angle_deg;
    result.critical_angle_deg = (n1 > n2)
        ? rad_to_deg(std::asin(n2 / n1))
        : std::numeric_limits<double>::quiet_NaN();

    const double sin_theta2 = n1 * std::sin(deg_to_rad(incident_angle_deg)) / n2;
    if (sin_theta2 > 1.0) {
        result.total_internal_reflection = true;
        result.refracted_angle_deg = std::numeric_limits<double>::quiet_NaN();
        return result;
    }
    result.total_internal_reflection = false;
    result.refracted_angle_deg = rad_to_deg(std::asin(sin_theta2));
    return result;
}

SphericalSurfaceResult spherical_surface(double n1, double n2, double radius_mm,
                                         double object_distance_mm) {
    require_positive(n1, "refractive index n1");
    require_positive(n2, "refractive index n2");
    require_nonzero(radius_mm, "radius R");
    require_positive(object_distance_mm, "object distance do");

    // n1/do + n2/di = (n2 - n1)/R  =>  n2/di = (n2 - n1)/R - n1/do
    const double rhs = (n2 - n1) / radius_mm - n1 / object_distance_mm;

    SphericalSurfaceResult result{};
    if (std::abs(rhs) < kEpsilon) {
        result.image_distance_mm = std::numeric_limits<double>::infinity();
        result.magnification = std::numeric_limits<double>::infinity();
        result.image_at_infinity = true;
        result.real_image = false;
        result.image_type = "at_infinity";
        return result;
    }
    result.image_distance_mm = n2 / rhs;
    result.magnification = -(n1 * result.image_distance_mm) / (n2 * object_distance_mm);
    result.image_at_infinity = false;
    result.real_image = result.image_distance_mm > 0.0;
    result.image_type = result.real_image ? "real" : "virtual";
    return result;
}

}  // namespace lens_optics
