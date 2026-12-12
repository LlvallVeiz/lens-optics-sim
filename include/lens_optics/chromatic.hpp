#pragma once

namespace lens_optics {

// Cauchy's equation (two-term approximation): n(lambda) = A + B / lambda^2,
// with lambda in micrometres and B in um^2.
// Coefficients below are a common textbook approximation for BK7 crown glass;
// they reproduce n ~= 1.517 at the 587 nm d-line but are NOT a substitute for
// the full Sellmeier data (see docs/RESEARCH.md).
inline constexpr double kBk7CauchyA = 1.5046;
inline constexpr double kBk7CauchyB_um2 = 0.00420;

double cauchy_index(double wavelength_nm, double a = kBk7CauchyA,
                    double b_um2 = kBk7CauchyB_um2);

// Focal length of a lens (lensmaker, thin form) at one wavelength.
double focal_length_at_wavelength(double wavelength_nm, double radius1_mm,
                                  double radius2_mm);

struct ChromaticResult {
    double wavelength1_nm;
    double wavelength2_nm;
    double index1;
    double index2;
    double focal1_mm;
    double focal2_mm;
    double focal_shift_mm;  // focal2 - focal1
};

// Longitudinal chromatic focal shift between two wavelengths for one lens.
ChromaticResult chromatic_shift(double radius1_mm, double radius2_mm,
                                double wavelength1_nm, double wavelength2_nm);

}  // namespace lens_optics
