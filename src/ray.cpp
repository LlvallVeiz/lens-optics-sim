#include "lens_optics/ray.hpp"

#include <cmath>
#include <limits>

#include "lens_optics/types.hpp"

namespace lens_optics {

namespace {

double dot(Vec2 a, Vec2 b) { return a.y * b.y + a.z * b.z; }

Vec2 add(Vec2 a, Vec2 b) { return {a.y + b.y, a.z + b.z}; }
Vec2 scale(Vec2 a, double s) { return {a.y * s, a.z * s}; }
Vec2 sub(Vec2 a, Vec2 b) { return {a.y - b.y, a.z - b.z}; }

// Smallest positive t where origin + t*direction meets the circle
// |P - centre| = radius. Returns NaN when there is no forward hit.
double intersect_circle(Vec2 origin, Vec2 direction, Vec2 centre, double radius) {
    const Vec2 oc = sub(origin, centre);
    const double b = dot(oc, direction);
    const double c = dot(oc, oc) - radius * radius;
    const double discriminant = b * b - c;
    if (discriminant < 0.0) {
        return std::numeric_limits<double>::quiet_NaN();
    }
    const double root = std::sqrt(discriminant);
    const double t_near = -b - root;
    const double t_far = -b + root;
    if (t_near > 1e-9) {
        return t_near;
    }
    if (t_far > 1e-9) {
        return t_far;
    }
    return std::numeric_limits<double>::quiet_NaN();
}

}  // namespace

ParaxialRay paraxial_translate(ParaxialRay ray, double distance_mm) {
    require_finite(distance_mm, "translation distance");
    return {ray.y_mm + distance_mm * ray.theta_rad, ray.theta_rad};
}

ParaxialRay paraxial_thin_lens(ParaxialRay ray, double focal_length_mm) {
    require_nonzero(focal_length_mm, "focal length f");
    return {ray.y_mm, ray.theta_rad - ray.y_mm / focal_length_mm};
}

bool refract_vector(Vec2 direction, Vec2 normal, double n1, double n2, Vec2& out) {
    require_positive(n1, "refractive index n1");
    require_positive(n2, "refractive index n2");
    const double eta = n1 / n2;
    const double cos_i = -dot(direction, normal);
    const double sin2_t = eta * eta * (1.0 - cos_i * cos_i);
    if (sin2_t > 1.0) {
        return false;  // total internal reflection
    }
    const double cos_t = std::sqrt(1.0 - sin2_t);
    out = add(scale(direction, eta), scale(normal, eta * cos_i - cos_t));
    return true;
}

ExactRayResult trace_biconvex_parallel(double height_mm, double radius_mm,
                                       double thickness_mm, double refractive_index) {
    require_finite(height_mm, "ray height");
    require_positive(radius_mm, "radius R");
    require_positive(thickness_mm, "thickness d");
    require_positive(refractive_index, "refractive index n");

    ExactRayResult result{};
    result.total_internal_reflection = false;
    result.missed_lens = false;
    result.axis_crossing_z_mm = std::numeric_limits<double>::quiet_NaN();

    // Lens centred at z = 0. Surface 1: vertex z=-d/2, R1=+R, centre z=-d/2+R.
    // Surface 2: vertex z=+d/2, R2=-R, centre z=+d/2-R.
    const Vec2 centre1{0.0, -thickness_mm / 2.0 + radius_mm};
    const Vec2 centre2{0.0, thickness_mm / 2.0 - radius_mm};

    Vec2 origin{height_mm, -thickness_mm / 2.0 - 50.0};
    Vec2 direction{0.0, 1.0};  // parallel to the axis, travelling +z
    result.points.push_back(origin);

    // --- Surface 1: air -> glass ---
    const double t1 = intersect_circle(origin, direction, centre1, radius_mm);
    if (!std::isfinite(t1)) {
        result.missed_lens = true;
        result.exit_direction = direction;
        return result;
    }
    const Vec2 hit1 = add(origin, scale(direction, t1));
    result.points.push_back(hit1);
    Vec2 normal1 = scale(sub(hit1, centre1), 1.0 / radius_mm);  // points outward (-z side)
    Vec2 inside{};
    if (!refract_vector(direction, normal1, 1.0, refractive_index, inside)) {
        result.total_internal_reflection = true;
        result.exit_direction = direction;
        return result;
    }

    // --- Surface 2: glass -> air ---
    const double t2 = intersect_circle(hit1, inside, centre2, radius_mm);
    if (!std::isfinite(t2)) {
        result.missed_lens = true;
        result.exit_direction = inside;
        return result;
    }
    const Vec2 hit2 = add(hit1, scale(inside, t2));
    result.points.push_back(hit2);
    Vec2 normal2 = scale(sub(hit2, centre2), 1.0 / radius_mm);  // points outward (+z side)
    if (dot(inside, normal2) > 0.0) {
        normal2 = scale(normal2, -1.0);  // refract_vector wants normal opposing the ray
    }
    Vec2 exit_dir{};
    if (!refract_vector(inside, normal2, refractive_index, 1.0, exit_dir)) {
        result.total_internal_reflection = true;
        result.exit_direction = inside;
        return result;
    }
    result.exit_direction = exit_dir;
    result.points.push_back(add(hit2, scale(exit_dir, 50.0)));

    if (std::abs(exit_dir.y) > kEpsilon) {
        const double t_cross = -hit2.y / exit_dir.y;
        if (t_cross > 0.0) {
            result.axis_crossing_z_mm = hit2.z + t_cross * exit_dir.z;
        }
    }
    return result;
}

}  // namespace lens_optics
