#pragma once

#include <vector>

namespace lens_optics {

// 2D meridional ray: z along the optical axis (light travels +z),
// y transverse height. direction is a unit vector (dy, dz).
struct Vec2 {
    double y;
    double z;
};

struct Ray2D {
    Vec2 origin;
    Vec2 direction;  // unit length
};

// Paraxial ray state (y, theta) with theta ~= dy/dz in radians.
struct ParaxialRay {
    double y_mm;
    double theta_rad;
};

ParaxialRay paraxial_translate(ParaxialRay ray, double distance_mm);
ParaxialRay paraxial_thin_lens(ParaxialRay ray, double focal_length_mm);

// Vector form of Snell's law. normal must oppose the incident direction
// (dot(direction, normal) < 0) and both vectors must be unit length.
// Returns false on total internal reflection (out is then untouched).
bool refract_vector(Vec2 direction, Vec2 normal, double n1, double n2, Vec2& out);

struct ExactRayResult {
    std::vector<Vec2> points;  // start, surface 1 hit, surface 2 hit, exit point
    Vec2 exit_direction;
    bool total_internal_reflection;
    bool missed_lens;
    // z where the exiting ray crosses the axis (NaN if it never does).
    double axis_crossing_z_mm;
};

// Exact (non-paraxial) trace of a ray parallel to the axis at height_mm
// through a symmetric biconvex lens centred at z = 0: vertex 1 at
// z = -thickness/2 with R1 = +radius, vertex 2 at z = +thickness/2 with
// R2 = -radius. Spherical surfaces, vector Snell refraction at both faces.
ExactRayResult trace_biconvex_parallel(double height_mm, double radius_mm,
                                       double thickness_mm, double refractive_index);

}  // namespace lens_optics
