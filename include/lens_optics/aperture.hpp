#pragma once

namespace lens_optics {

// f-number N = f / D (focal length over clear aperture diameter).
double f_number(double focal_length_mm, double aperture_diameter_mm);

// Numerical aperture in air, paraxial approximation NA ~= D / (2f) = 1/(2N).
double numerical_aperture_approx(double focal_length_mm, double aperture_diameter_mm);

// Numerical aperture from the exact cone half-angle: NA = sin(atan(D/(2f))).
double numerical_aperture_exact(double focal_length_mm, double aperture_diameter_mm);

// Airy disk diameter (first dark ring) = 2.44 * lambda * N. Result in um.
double airy_disk_diameter_um(double wavelength_nm, double f_number_value);

}  // namespace lens_optics
