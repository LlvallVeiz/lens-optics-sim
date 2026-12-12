#include "lens_optics/chromatic.hpp"

#include "lens_optics/lensmaker.hpp"
#include "lens_optics/types.hpp"

namespace lens_optics {

double cauchy_index(double wavelength_nm, double a, double b_um2) {
    require_positive(wavelength_nm, "wavelength");
    require_finite(a, "Cauchy A");
    require_finite(b_um2, "Cauchy B");
    const double lambda_um = wavelength_nm / 1000.0;
    return a + b_um2 / (lambda_um * lambda_um);
}

double focal_length_at_wavelength(double wavelength_nm, double radius1_mm,
                                  double radius2_mm) {
    return lensmaker_focal_length(cauchy_index(wavelength_nm), radius1_mm, radius2_mm, 0.0);
}

ChromaticResult chromatic_shift(double radius1_mm, double radius2_mm,
                                double wavelength1_nm, double wavelength2_nm) {
    ChromaticResult result{};
    result.wavelength1_nm = wavelength1_nm;
    result.wavelength2_nm = wavelength2_nm;
    result.index1 = cauchy_index(wavelength1_nm);
    result.index2 = cauchy_index(wavelength2_nm);
    result.focal1_mm = focal_length_at_wavelength(wavelength1_nm, radius1_mm, radius2_mm);
    result.focal2_mm = focal_length_at_wavelength(wavelength2_nm, radius1_mm, radius2_mm);
    result.focal_shift_mm = result.focal2_mm - result.focal1_mm;
    return result;
}

}  // namespace lens_optics
