#pragma once

#include <string>

namespace lens_optics {

struct SnellResult {
    double incident_angle_deg;
    double refracted_angle_deg;  // meaningful only when !total_internal_reflection
    bool total_internal_reflection;
    double critical_angle_deg;   // NaN when n1 <= n2 (no critical angle)
};

// Snell's law: n1*sin(theta1) = n2*sin(theta2). Angles in degrees from the
// surface normal, 0 <= theta1 < 90.
SnellResult snell(double n1, double n2, double incident_angle_deg);

struct SphericalSurfaceResult {
    double image_distance_mm;  // +inf when the image is at infinity
    double magnification;      // m = -(n1*di) / (n2*do)
    bool image_at_infinity;
    bool real_image;
    std::string image_type;
};

// Refraction at a single spherical surface:
//   n1/do + n2/di = (n2 - n1)/R
// R > 0 when the centre of curvature is on the outgoing (right) side.
SphericalSurfaceResult spherical_surface(double n1, double n2, double radius_mm,
                                         double object_distance_mm);

}  // namespace lens_optics
