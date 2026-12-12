#pragma once

#include "lens_optics/thin_lens.hpp"

namespace lens_optics {

struct TwoLensResult {
    ThinLensResult first;
    double object_distance_2_mm;  // may be < 0 (virtual object for lens 2)
    double image_distance_2_mm;   // relative to lens 2
    double magnification_1;
    double magnification_2;
    double total_magnification;
    bool image_at_infinity;
};

// Sequential two-thin-lens system. The image from lens 1 becomes the object
// for lens 2: do2 = separation - di1. do2 < 0 means lens 2 intercepts the
// rays before the first image forms (a virtual object), which the same
// thin-lens equation still handles. separation_mm must be > 0.
TwoLensResult two_lens_system(double focal1_mm, double focal2_mm,
                              double separation_mm, double object_distance_mm);

// Paraxial ABCD (ray-transfer) matrix for [y; theta], light left to right.
struct AbcdMatrix {
    double a, b, c, d;
};

AbcdMatrix abcd_translation(double distance_mm);
AbcdMatrix abcd_thin_lens(double focal_length_mm);
AbcdMatrix abcd_multiply(const AbcdMatrix& left, const AbcdMatrix& right);
// Whole system: M = Lens2 * Translation(separation) * Lens1.
AbcdMatrix abcd_two_lens(double focal1_mm, double focal2_mm, double separation_mm);
// Effective focal length EFL = -1/C (in air). Returns +inf if C == 0 (afocal).
double effective_focal_length(const AbcdMatrix& matrix);

}  // namespace lens_optics
