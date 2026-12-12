// Hand-checked unit tests. Every expected value below is worked out in the
// comment next to it, independent of the implementation under test.
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>

#include "lens_optics/aperture.hpp"
#include "lens_optics/chromatic.hpp"
#include "lens_optics/lensmaker.hpp"
#include "lens_optics/ray.hpp"
#include "lens_optics/refraction.hpp"
#include "lens_optics/system.hpp"
#include "lens_optics/thin_lens.hpp"
#include "lens_optics/types.hpp"

namespace {

int g_checks = 0;
int g_failures = 0;

void check(bool condition, const char* label) {
    ++g_checks;
    if (!condition) {
        ++g_failures;
        std::cerr << "FAIL: " << label << "\n";
    }
}

void check_near(double actual, double expected, double tolerance, const char* label) {
    ++g_checks;
    if (!(std::abs(actual - expected) <= tolerance)) {
        ++g_failures;
        std::cerr << "FAIL: " << label << " (got " << actual << ", expected " << expected
                  << " +/- " << tolerance << ")\n";
    }
}

template <typename Fn>
void check_throws(Fn&& fn, const char* label) {
    ++g_checks;
    try {
        fn();
    } catch (const std::invalid_argument&) {
        return;
    } catch (...) {
    }
    ++g_failures;
    std::cerr << "FAIL: " << label << " (expected std::invalid_argument)\n";
}

using namespace lens_optics;
constexpr double kInf = std::numeric_limits<double>::infinity();

void test_thin_lens() {
    // f=50, do=150: di = 50*150/(150-50) = 75, m = -75/150 = -0.5.
    const auto a = thin_lens(50.0, 150.0);
    check_near(a.image_distance_mm, 75.0, 1e-9, "single di=75");
    check_near(a.magnification, -0.5, 1e-9, "single m=-0.5");
    check(a.real_image && a.inverted && a.image_type == "real", "single real inverted");

    // Object in the focal plane -> image at infinity.
    const auto b = thin_lens(50.0, 50.0);
    check(b.image_at_infinity && std::isinf(b.image_distance_mm), "do=f at infinity");

    // do < f (magnifying glass): di = 50*25/(25-50) = -50, m = +2, virtual upright.
    const auto c = thin_lens(50.0, 25.0);
    check_near(c.image_distance_mm, -50.0, 1e-9, "do<f di=-50");
    check_near(c.magnification, 2.0, 1e-9, "do<f m=2");
    check(!c.real_image && !c.inverted && c.image_type == "virtual", "do<f virtual upright");

    // Diverging lens f=-50, do=100: di = -50*100/150 = -33.333..., m = +1/3.
    const auto d = thin_lens(-50.0, 100.0);
    check_near(d.image_distance_mm, -100.0 / 3.0, 1e-9, "diverging di=-33.33");
    check_near(d.magnification, 1.0 / 3.0, 1e-9, "diverging m=1/3");

    // Distant object images near the focal plane.
    const auto e = thin_lens(50.0, 1.0e6);
    check_near(e.image_distance_mm, 50.0, 0.01, "distant object di~f");

    check_throws([] { thin_lens(0.0, 100.0); }, "f=0 throws");
    check_throws([] { thin_lens(50.0, 0.0); }, "do=0 throws");
    check_throws([] { thin_lens(50.0, -10.0); }, "do<0 throws");
}

void test_lensmaker() {
    // Biconvex R1=100, R2=-100, n=1.5: 1/f = 0.5*(1/100 + 1/100) = 0.01 -> f=100.
    check_near(lensmaker_focal_length(1.5, 100.0, -100.0), 100.0, 1e-9, "biconvex f=100");
    // Plano-convex R1=50, R2=inf, n=1.5: 1/f = 0.5*(1/50) = 0.01 -> f=100.
    check_near(lensmaker_focal_length(1.5, 50.0, kInf), 100.0, 1e-9, "plano-convex f=100");
    // Biconcave flips the sign.
    check_near(lensmaker_focal_length(1.5, -100.0, 100.0), -100.0, 1e-9, "biconcave f=-100");
    // Thick biconvex d=10: bracket = 0.02 + 0.5*10/(1.5*100*(-100))
    //   = 0.02 - 0.0003333 = 0.0196667; 1/f = 0.5*that -> f = 101.6949...
    check_near(lensmaker_focal_length(1.5, 100.0, -100.0, 10.0), 101.6949, 1e-3,
               "thick biconvex f=101.69");
    check_throws([] { lensmaker_focal_length(1.5, 0.0, -100.0); }, "R1=0 throws");
    check_throws([] { lensmaker_focal_length(-1.5, 100.0, -100.0); }, "n<0 throws");
}

void test_system() {
    // f1=50, do=150 -> di1=75, m1=-0.5. Separation 125 -> do2=50.
    // f2=25 -> di2 = 25*50/(50-25) = 50, m2=-1. Total m = +0.5.
    const auto r = two_lens_system(50.0, 25.0, 125.0, 150.0);
    check_near(r.first.image_distance_mm, 75.0, 1e-9, "system di1=75");
    check_near(r.object_distance_2_mm, 50.0, 1e-9, "system do2=50");
    check_near(r.image_distance_2_mm, 50.0, 1e-9, "system di2=50");
    check_near(r.magnification_1, -0.5, 1e-9, "system m1=-0.5");
    check_near(r.magnification_2, -1.0, 1e-9, "system m2=-1");
    check_near(r.total_magnification, 0.5, 1e-9, "system m_total=0.5");

    // ABCD by hand for the same pair: M = L2 * T(125) * L1
    //   T*L1 = [[1-125/50, 125], [-1/50, 1]] = [[-1.5, 125], [-0.02, 1]]
    //   M = [[-1.5, 125], [0.04, -4]], det = 6 - 5 = 1, EFL = -1/0.04 = -25.
    const auto m = abcd_two_lens(50.0, 25.0, 125.0);
    check_near(m.a, -1.5, 1e-9, "ABCD A=-1.5");
    check_near(m.b, 125.0, 1e-9, "ABCD B=125");
    check_near(m.c, 0.04, 1e-9, "ABCD C=0.04");
    check_near(m.d, -4.0, 1e-9, "ABCD D=-4");
    check_near(m.a * m.d - m.b * m.c, 1.0, 1e-9, "ABCD determinant=1");
    check_near(effective_focal_length(m), -25.0, 1e-9, "EFL=-25");

    check_throws([] { two_lens_system(50.0, 25.0, 0.0, 150.0); }, "separation=0 throws");
}

void test_refraction() {
    // Air -> glass, 30 deg: sin(theta2) = sin(30)/1.5 = 1/3
    //   theta2 = asin(1/3) = 19.47122063 deg.
    const auto a = snell(1.0, 1.5, 30.0);
    check(!a.total_internal_reflection, "snell 30deg refracts");
    check_near(a.refracted_angle_deg, 19.47122063, 1e-6, "snell 30deg -> 19.4712deg");

    // Glass -> air at 60 deg: critical angle asin(1/1.5) = 41.81031490 deg,
    // 60 > 41.81, so total internal reflection.
    const auto b = snell(1.5, 1.0, 60.0);
    check(b.total_internal_reflection, "snell 60deg glass->air TIR");
    check_near(b.critical_angle_deg, 41.81031490, 1e-6, "critical angle 41.8103deg");

    // Normal incidence passes straight through.
    check_near(snell(1.0, 1.5, 0.0).refracted_angle_deg, 0.0, 1e-12, "snell 0deg");
    check_throws([] { snell(1.0, 1.5, 90.0); }, "angle=90 throws");

    // Single spherical surface n1=1, n2=1.5, R=100:
    //   do=300: 1/300 + 1.5/di = 0.5/100 = 0.005 -> 1.5/di = 1/600 -> di=900,
    //           m = -(1*900)/(1.5*300) = -2.
    const auto s1 = spherical_surface(1.0, 1.5, 100.0, 300.0);
    check_near(s1.image_distance_mm, 900.0, 1e-9, "surface di=900");
    check_near(s1.magnification, -2.0, 1e-9, "surface m=-2");
    //   do=100: 0.01 + 1.5/di = 0.005 -> di = -300, m = +2 (virtual).
    const auto s2 = spherical_surface(1.0, 1.5, 100.0, 100.0);
    check_near(s2.image_distance_mm, -300.0, 1e-9, "surface di=-300");
    check_near(s2.magnification, 2.0, 1e-9, "surface m=2");
    //   do=200: 1/200 = 0.005 = (n2-n1)/R -> image at infinity.
    check(spherical_surface(1.0, 1.5, 100.0, 200.0).image_at_infinity,
          "surface do=200 at infinity");
}

void test_aperture() {
    // f=50, D=25 -> N=2, NA approx = 25/100 = 0.25,
    // NA exact = sin(atan(0.25)) = 0.2425356250...
    check_near(f_number(50.0, 25.0), 2.0, 1e-12, "f-number=2");
    check_near(numerical_aperture_approx(50.0, 25.0), 0.25, 1e-12, "NA approx=0.25");
    check_near(numerical_aperture_exact(50.0, 25.0), 0.2425356250, 1e-9, "NA exact");
    // Airy diameter = 2.44 * 0.55 um * 2 = 2.684 um.
    check_near(airy_disk_diameter_um(550.0, 2.0), 2.684, 1e-9, "Airy=2.684um");
    check_throws([] { f_number(50.0, 0.0); }, "D=0 throws");
}

void test_chromatic() {
    // Cauchy BK7 approx: n(587nm) = 1.5046 + 0.00420/0.587^2 = 1.5168 (~1.517).
    check_near(cauchy_index(587.0), 1.517, 1e-3, "Cauchy n(587)~1.517");
    // Normal dispersion: blue bends more than red.
    check(cauchy_index(486.0) > cauchy_index(587.0), "n(486) > n(587)");
    check(cauchy_index(587.0) > cauchy_index(656.0), "n(587) > n(656)");

    // Biconvex R=100/-100: f = 50/(n-1). f(486)=95.72, f(656)=97.21,
    // so red focuses ~1.49 mm farther than blue.
    const auto shift = chromatic_shift(100.0, -100.0, 486.0, 656.0);
    check_near(shift.focal1_mm, 95.72, 0.01, "f(486)~95.72");
    check_near(shift.focal2_mm, 97.21, 0.01, "f(656)~97.21");
    check_near(shift.focal_shift_mm, 1.49, 0.02, "focal shift ~1.49mm");
}

void test_rays() {
    // Paraxial: y=10, theta=0.01, translate 100 -> y = 10 + 100*0.01 = 11.
    check_near(paraxial_translate({10.0, 0.01}, 100.0).y_mm, 11.0, 1e-12,
               "paraxial translate y=11");
    // Thin lens f=50 at y=10: theta = 0 - 10/50 = -0.2; after 50 mm y = 0.
    const auto bent = paraxial_thin_lens({10.0, 0.0}, 50.0);
    check_near(bent.theta_rad, -0.2, 1e-12, "paraxial lens theta=-0.2");
    check_near(paraxial_translate(bent, 50.0).y_mm, 0.0, 1e-12,
               "paraxial ray crosses axis at f");

    // Vector Snell at normal incidence: direction unchanged.
    Vec2 out{};
    check(refract_vector({0.0, 1.0}, {0.0, -1.0}, 1.0, 1.5, out), "vector snell normal ok");
    check_near(out.y, 0.0, 1e-12, "vector snell normal y=0");
    check_near(out.z, 1.0, 1e-12, "vector snell normal z=1");
    // Glass -> air at 60 deg from the normal must TIR.
    const double s60 = std::sin(deg_to_rad(60.0));
    const double c60 = std::cos(deg_to_rad(60.0));
    check(!refract_vector({s60, c60}, {0.0, -1.0}, 1.5, 1.0, out), "vector snell TIR");

    // Exact trace on the optical axis: straight through, no bending.
    const auto axis = trace_biconvex_parallel(0.0, 100.0, 10.0, 1.5);
    check(!axis.missed_lens && !axis.total_internal_reflection, "axis ray passes");
    check_near(axis.exit_direction.y, 0.0, 1e-12, "axis ray exit dy=0");
    check_near(axis.exit_direction.z, 1.0, 1e-12, "axis ray exit dz=1");

    // Exact trace at h=10 (R=100, n=1.5, thin f=100): ray bends toward the
    // axis and crosses it near (slightly inside) the paraxial focus.
    const auto off = trace_biconvex_parallel(10.0, 100.0, 10.0, 1.5);
    check(!off.missed_lens && !off.total_internal_reflection, "h=10 ray passes");
    check(off.exit_direction.y < 0.0, "h=10 ray bends toward axis");
    check(off.axis_crossing_z_mm > 85.0 && off.axis_crossing_z_mm < 110.0,
          "h=10 crossing near f=100");

    // A ray higher than the surface radius misses the lens entirely.
    check(trace_biconvex_parallel(150.0, 100.0, 10.0, 1.5).missed_lens, "h>R misses");
}

}  // namespace

int main() {
    test_thin_lens();
    test_lensmaker();
    test_system();
    test_refraction();
    test_aperture();
    test_chromatic();
    test_rays();

    if (g_failures == 0) {
        std::cout << "All " << g_checks << " checks passed.\n";
        return 0;
    }
    std::cerr << g_failures << " of " << g_checks << " checks FAILED.\n";
    return 1;
}
