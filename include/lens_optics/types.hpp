#pragma once

#include <cmath>
#include <stdexcept>
#include <string>

namespace lens_optics {

// Sign convention used throughout this project (see README.md):
//   * Light travels from left to right.
//   * Object distance do > 0 for a real object on the incoming (left) side.
//   * Image distance di > 0 for a real image on the outgoing (right) side;
//     di < 0 means a virtual image on the incoming side.
//   * Focal length f > 0 for a converging lens, f < 0 for a diverging lens.
//   * Radius R > 0 when the centre of curvature is to the right of a surface.
// All lengths are in millimetres unless a name says otherwise (e.g. _nm, _um).

inline constexpr double kPi = 3.14159265358979323846;
inline constexpr double kEpsilon = 1e-12;

inline double deg_to_rad(double degrees) { return degrees * kPi / 180.0; }
inline double rad_to_deg(double radians) { return radians * 180.0 / kPi; }

inline void require_finite(double value, const std::string& name) {
    if (!std::isfinite(value)) {
        throw std::invalid_argument(name + " must be a finite number");
    }
}

inline void require_nonzero(double value, const std::string& name) {
    require_finite(value, name);
    if (std::abs(value) < kEpsilon) {
        throw std::invalid_argument(name + " must not be zero");
    }
}

inline void require_positive(double value, const std::string& name) {
    require_finite(value, name);
    if (value <= 0.0) {
        throw std::invalid_argument(name + " must be > 0");
    }
}

}  // namespace lens_optics
