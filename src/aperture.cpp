#include "lens_optics/aperture.hpp"

#include <cmath>

#include "lens_optics/types.hpp"

namespace lens_optics {

double f_number(double focal_length_mm, double aperture_diameter_mm) {
    require_positive(focal_length_mm, "focal length f");
    require_positive(aperture_diameter_mm, "aperture diameter D");
    return focal_length_mm / aperture_diameter_mm;
}

double numerical_aperture_approx(double focal_length_mm, double aperture_diameter_mm) {
    require_positive(focal_length_mm, "focal length f");
    require_positive(aperture_diameter_mm, "aperture diameter D");
    return aperture_diameter_mm / (2.0 * focal_length_mm);
}

double numerical_aperture_exact(double focal_length_mm, double aperture_diameter_mm) {
    require_positive(focal_length_mm, "focal length f");
    require_positive(aperture_diameter_mm, "aperture diameter D");
    return std::sin(std::atan(aperture_diameter_mm / (2.0 * focal_length_mm)));
}

double airy_disk_diameter_um(double wavelength_nm, double f_number_value) {
    require_positive(wavelength_nm, "wavelength");
    require_positive(f_number_value, "f-number");
    // 2.44 * lambda * N, with lambda converted nm -> um.
    return 2.44 * (wavelength_nm / 1000.0) * f_number_value;
}

}  // namespace lens_optics
