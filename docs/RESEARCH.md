# Research notes — lens-optics-sim

Background and sources behind the formulas implemented in this project.
No formula here is novel; the goal is a correct, hand-checkable
implementation of standard geometrical optics.

## Sign convention

Optics texts use several competing sign conventions, and mixing them is the
most common source of wrong answers. This project fixes one convention
everywhere (headers, CLI, tests):

- Light travels left to right.
- Object distance `do > 0` for a real object on the incoming side.
- Image distance `di > 0` for a real image on the outgoing side;
  `di < 0` is a virtual image on the incoming side.
- Focal length `f > 0` converging, `f < 0` diverging.
- Radius `R > 0` when the centre of curvature is to the right of a surface.

This matches the "real-is-positive" convention used by OpenStax University
Physics for thin lenses. Note that some European/Gaussian conventions flip
the sign of `do`, so formulas copied from another source must be translated,
not pasted.

## Thin lens and magnification

`1/f = 1/do + 1/di`, lateral magnification `m = -di/do`. Consequences the
code and tests exercise explicitly: an object in the focal plane (`do = f`)
images at infinity; `do < f` for a converging lens gives a virtual, upright,
magnified image (the magnifying-glass regime); a diverging lens (`f < 0`)
always gives a virtual, upright, reduced image for a real object.

## Lensmaker's equation

`1/f = (n - 1) [ 1/R1 - 1/R2 + (n - 1)d / (n R1 R2) ]` for a lens in air,
with the thickness term dropped for a thin lens. Sanity anchor used in the
tests: biconvex `R1 = 100 mm`, `R2 = -100 mm`, `n = 1.5` gives
`1/f = 0.5 (1/100 + 1/100) = 0.01 /mm`, so `f = 100 mm`. A flat surface is
`R = inf` and contributes nothing.

## Two-lens systems and ABCD matrices

Sequential imaging (image of lens 1 = object of lens 2, `do2 = L - di1`,
total magnification `m = m1 * m2`) and the paraxial ray-transfer (ABCD)
matrix view describe the same physics. ABCD matrices multiply in reverse
order of travel: `M = Lens2 · Translation(L) · Lens1` for the ray vector
`[y; theta]`. In air the determinant is 1 and the effective focal length is
`EFL = -1/C`. The worked example in the README (f1 = 50, f2 = 25, L = 125 mm)
is a useful reminder that a widely separated pair of converging lenses can
have a *negative* effective focal length (-25 mm) even though it still forms
a perfectly good real image of a nearby object — EFL describes the system's
behaviour for distant objects, not for every object distance.

## Refraction: Snell and the single spherical surface

Snell's law `n1 sin(theta1) = n2 sin(theta2)`; total internal reflection
occurs going to a lower index beyond the critical angle
`theta_c = asin(n2/n1)` (41.81° for glass n = 1.5 to air). The paraxial
single-surface imaging equation `n1/do + n2/di = (n2 - n1)/R` with
magnification `m = -(n1 di)/(n2 do)` is the building block the lensmaker
equation is derived from (two such refractions back to back).

## Aperture, numerical aperture, Airy disk

`N = f/D` (f-number). Numerical aperture in air is approximately
`NA ≈ D/(2f) = 1/(2N)`; the exact cone value `sin(atan(D/(2f)))` is
reported alongside because the approximation overstates NA at fast
apertures (0.2500 vs 0.2425 at f/2). Diffraction sets the smallest spot:
Airy disk diameter `2.44 lambda N` (2.684 µm at 550 nm, f/2).

## Chromatic aberration and Cauchy's equation

Glass index depends on wavelength (normal dispersion: blue bends more).
This project uses the two-term Cauchy approximation
`n(lambda) = A + B/lambda^2` with `A = 1.5046`, `B = 0.00420 µm²`, a common
textbook fit for BK7 crown glass. It reproduces `n ≈ 1.517` at the 587 nm
d-line and gives a blue-to-red (486 → 656 nm) focal shift of about 1.49 mm
for the R = ±100 mm biconvex example — the right order of magnitude for
longitudinal chromatic aberration in a singlet. It is an approximation:
production optical design uses the full Sellmeier coefficients published by
the glass manufacturer (see the refractiveindex.info BK7 entry below), and
Cauchy fits degrade outside the visible band they were fitted on.

## Paraxial vs exact ray tracing

Paraxial optics linearises `sin(theta) ≈ theta`, which makes imaging
equations and ABCD matrices exact *within that approximation*. The exact
tracer in `src/ray.cpp` instead intersects the ray with the two spherical
surfaces and applies the vector form of Snell's law at each face, so it
shows real effects the paraxial model hides — e.g. spherical aberration:
a ray at height 10 mm through the R = 100 mm, d = 10 mm, n = 1.5 biconvex
lens crosses the axis at z = 101.72 mm from the lens centre rather than
exactly at the thin-lens focal point, because the thick lens's principal
planes are offset from its centre and marginal rays focus differently from
paraxial ones. Comparing the two is the point of having both.

## Limitations of the underlying models

- Thin-lens and ABCD results are paraxial; they say nothing about
  aberrations, vignetting, or finite apertures.
- The exact tracer is 2D (meridional plane), one symmetric biconvex lens,
  spherical surfaces only — no aspheres, no coatings, no polarisation.
- Cauchy dispersion is a rough visible-band fit for one glass (BK7-like).
- Airy disk size assumes a circular, unobstructed aperture and
  diffraction-limited performance.

## References

- OpenStax, *University Physics Volume 3* (geometric optics, thin lenses,
  refraction) — https://openstax.org/details/books/university-physics-volume-3
- "Lensmaker's equation", Wikipedia —
  https://en.wikipedia.org/wiki/Lensmaker%27s_equation
- "Snell's law", Wikipedia — https://en.wikipedia.org/wiki/Snell%27s_law
- "Cauchy's equation", Wikipedia —
  https://en.wikipedia.org/wiki/Cauchy%27s_equation
- "Ray transfer matrix analysis", Wikipedia —
  https://en.wikipedia.org/wiki/Ray_transfer_matrix_analysis
- "Numerical aperture", Wikipedia —
  https://en.wikipedia.org/wiki/Numerical_aperture
- "Airy disk", Wikipedia — https://en.wikipedia.org/wiki/Airy_disk
- M. N. Polyanskiy, "Refractive index database", BK7 (SCHOTT) entry —
  https://refractiveindex.info/?shelf=glass&book=BK7&page=SCHOTT
