#pragma once

namespace lens_optics {

// Lensmaker's equation for a lens in air:
//   1/f = (n - 1) * [ 1/R1 - 1/R2 + (n - 1)*d / (n*R1*R2) ]
// R1/R2 follow the project sign convention (R > 0: centre to the right).
// Use a very large radius (or the CLI token "inf") for a flat surface.
// thickness_mm may be 0 for the thin-lens form. Throws on n <= 0,
// negative thickness, or a zero radius.
double lensmaker_focal_length(double refractive_index, double radius1_mm,
                              double radius2_mm, double thickness_mm = 0.0);

}  // namespace lens_optics
