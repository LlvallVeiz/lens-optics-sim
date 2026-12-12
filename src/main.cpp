// lens-optics-sim CLI. Sign convention: light travels left to right,
// do > 0 real object, di > 0 real image, f > 0 converging lens.
// All lengths in mm, angles in degrees, wavelengths in nm unless stated.

#include <cmath>
#include <iomanip>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "lens_optics/aperture.hpp"
#include "lens_optics/chromatic.hpp"
#include "lens_optics/lensmaker.hpp"
#include "lens_optics/ray.hpp"
#include "lens_optics/refraction.hpp"
#include "lens_optics/system.hpp"
#include "lens_optics/thin_lens.hpp"
#include "lens_optics/types.hpp"

namespace {

using lens_optics::rad_to_deg;
using Flags = std::map<std::string, std::string>;

void print_usage(std::ostream& out) {
    out << "lens-optics-sim - thin-lens / geometrical optics calculator\n"
           "\n"
           "Usage: lens-optics <subcommand> [--flag value ...]\n"
           "\n"
           "Subcommands:\n"
           "  single     --f <mm> --do <mm>\n"
           "  system     --f1 <mm> --f2 <mm> --separation <mm> --do <mm>\n"
           "  lensmaker  --n <index> --r1 <mm> --r2 <mm> [--thickness <mm>]\n"
           "  snell      --n1 <index> --n2 <index> --angle <deg>\n"
           "  surface    --n1 <index> --n2 <index> --r <mm> --do <mm>\n"
           "  aperture   --f <mm> --diameter <mm> [--wavelength <nm>]\n"
           "  chromatic  --r1 <mm> --r2 <mm> --lambda1 <nm> --lambda2 <nm>\n"
           "  ray        --height <mm> --radius <mm> --thickness <mm> --n <index>\n"
           "  sweep      --f <mm> --start <mm> --end <mm> --step <mm>   (CSV to stdout)\n"
           "\n"
           "Sign convention: light left to right, do > 0 real object,\n"
           "di > 0 real image, f > 0 converging. Use --r1 inf for a flat surface.\n"
           "Run 'lens-optics --help' for this text.\n";
}

double parse_number(const std::string& text, const std::string& flag) {
    try {
        std::size_t used = 0;
        const double value = std::stod(text, &used);
        if (used != text.size()) {
            throw std::invalid_argument("trailing characters");
        }
        return value;
    } catch (const std::exception&) {
        throw std::invalid_argument("invalid number for --" + flag + ": '" + text + "'");
    }
}

Flags parse_flags(const std::vector<std::string>& args, const std::set<std::string>& allowed) {
    Flags flags;
    for (std::size_t i = 0; i < args.size(); ++i) {
        const std::string& arg = args[i];
        if (arg.rfind("--", 0) != 0 || arg.size() <= 2) {
            throw std::invalid_argument("unexpected argument '" + arg + "' (expected --flag value)");
        }
        const std::string name = arg.substr(2);
        if (allowed.count(name) == 0) {
            throw std::invalid_argument("unknown flag --" + name + " for this subcommand");
        }
        if (i + 1 >= args.size()) {
            throw std::invalid_argument("missing value for --" + name);
        }
        flags[name] = args[++i];
    }
    return flags;
}

double required(const Flags& flags, const std::string& name) {
    const auto it = flags.find(name);
    if (it == flags.end()) {
        throw std::invalid_argument("missing required flag --" + name);
    }
    return parse_number(it->second, name);
}

double optional(const Flags& flags, const std::string& name, double fallback) {
    const auto it = flags.find(name);
    return it == flags.end() ? fallback : parse_number(it->second, name);
}

std::string fmt(double value, int precision = 4) {
    if (std::isinf(value)) {
        return value > 0 ? "inf" : "-inf";
    }
    if (std::isnan(value)) {
        return "nan";
    }
    std::ostringstream stream;
    stream << std::fixed << std::setprecision(precision) << value;
    return stream.str();
}

int cmd_single(const std::vector<std::string>& args) {
    const Flags flags = parse_flags(args, {"f", "do"});
    const auto r = lens_optics::thin_lens(required(flags, "f"), required(flags, "do"));
    std::cout << "Thin lens: f = " << fmt(r.focal_length_mm) << " mm, do = "
              << fmt(r.object_distance_mm) << " mm\n";
    if (r.image_at_infinity) {
        std::cout << "di = inf (image at infinity, outgoing rays parallel)\n";
    } else {
        std::cout << "di = " << fmt(r.image_distance_mm) << " mm\n"
                  << "magnification m = " << fmt(r.magnification) << "\n"
                  << "image type = " << r.image_type
                  << (r.inverted ? ", inverted" : ", upright") << "\n";
    }
    return 0;
}

int cmd_system(const std::vector<std::string>& args) {
    const Flags flags = parse_flags(args, {"f1", "f2", "separation", "do"});
    const double f1 = required(flags, "f1");
    const double f2 = required(flags, "f2");
    const double separation = required(flags, "separation");
    const auto r = lens_optics::two_lens_system(f1, f2, separation, required(flags, "do"));
    const auto matrix = lens_optics::abcd_two_lens(f1, f2, separation);
    std::cout << "Two-lens system: f1 = " << fmt(f1) << " mm, f2 = " << fmt(f2)
              << " mm, separation = " << fmt(separation) << " mm\n"
              << "lens 1: di1 = " << fmt(r.first.image_distance_mm)
              << " mm, m1 = " << fmt(r.magnification_1) << "\n"
              << "lens 2: do2 = " << fmt(r.object_distance_2_mm)
              << " mm, di2 = " << fmt(r.image_distance_2_mm)
              << " mm, m2 = " << fmt(r.magnification_2) << "\n"
              << "total magnification = " << fmt(r.total_magnification) << "\n"
              << "ABCD matrix = [[" << fmt(matrix.a) << ", " << fmt(matrix.b) << "], ["
              << fmt(matrix.c, 6) << ", " << fmt(matrix.d) << "]]\n"
              << "effective focal length = "
              << fmt(lens_optics::effective_focal_length(matrix)) << " mm\n";
    return 0;
}

int cmd_lensmaker(const std::vector<std::string>& args) {
    const Flags flags = parse_flags(args, {"n", "r1", "r2", "thickness"});
    const double n = required(flags, "n");
    const double r1 = required(flags, "r1");
    const double r2 = required(flags, "r2");
    const double thickness = optional(flags, "thickness", 0.0);
    const double f = lens_optics::lensmaker_focal_length(n, r1, r2, thickness);
    std::cout << "Lensmaker: n = " << fmt(n) << ", R1 = " << fmt(r1) << " mm, R2 = "
              << fmt(r2) << " mm, thickness = " << fmt(thickness) << " mm\n"
              << "focal length f = " << fmt(f) << " mm\n";
    return 0;
}

int cmd_snell(const std::vector<std::string>& args) {
    const Flags flags = parse_flags(args, {"n1", "n2", "angle"});
    const double n1 = required(flags, "n1");
    const double n2 = required(flags, "n2");
    const auto r = lens_optics::snell(n1, n2, required(flags, "angle"));
    std::cout << "Snell: n1 = " << fmt(n1) << ", n2 = " << fmt(n2)
              << ", incident angle = " << fmt(r.incident_angle_deg) << " deg\n";
    if (!std::isnan(r.critical_angle_deg)) {
        std::cout << "critical angle = " << fmt(r.critical_angle_deg) << " deg\n";
    }
    if (r.total_internal_reflection) {
        std::cout << "total internal reflection (no refracted ray)\n";
    } else {
        std::cout << "refracted angle = " << fmt(r.refracted_angle_deg) << " deg\n";
    }
    return 0;
}

int cmd_surface(const std::vector<std::string>& args) {
    const Flags flags = parse_flags(args, {"n1", "n2", "r", "do"});
    const auto r = lens_optics::spherical_surface(required(flags, "n1"), required(flags, "n2"),
                                                  required(flags, "r"), required(flags, "do"));
    if (r.image_at_infinity) {
        std::cout << "di = inf (image at infinity)\n";
    } else {
        std::cout << "di = " << fmt(r.image_distance_mm) << " mm\n"
                  << "magnification m = " << fmt(r.magnification) << "\n"
                  << "image type = " << r.image_type << "\n";
    }
    return 0;
}

int cmd_aperture(const std::vector<std::string>& args) {
    const Flags flags = parse_flags(args, {"f", "diameter", "wavelength"});
    const double f = required(flags, "f");
    const double diameter = required(flags, "diameter");
    const double wavelength = optional(flags, "wavelength", 550.0);
    const double n = lens_optics::f_number(f, diameter);
    std::cout << "Aperture: f = " << fmt(f) << " mm, D = " << fmt(diameter) << " mm\n"
              << "f-number N = " << fmt(n) << "\n"
              << "NA (approx D/2f) = " << fmt(lens_optics::numerical_aperture_approx(f, diameter), 6) << "\n"
              << "NA (exact cone) = " << fmt(lens_optics::numerical_aperture_exact(f, diameter), 6) << "\n"
              << "Airy disk diameter at " << fmt(wavelength, 0) << " nm = "
              << fmt(lens_optics::airy_disk_diameter_um(wavelength, n)) << " um\n";
    return 0;
}

int cmd_chromatic(const std::vector<std::string>& args) {
    const Flags flags = parse_flags(args, {"r1", "r2", "lambda1", "lambda2"});
    const double r1 = required(flags, "r1");
    const double r2 = required(flags, "r2");
    const auto r = lens_optics::chromatic_shift(r1, r2, required(flags, "lambda1"),
                                                required(flags, "lambda2"));
    std::cout << "Chromatic (BK7 Cauchy approx A=1.5046, B=0.00420 um^2): R1 = "
              << fmt(r1) << " mm, R2 = " << fmt(r2) << " mm\n"
              << "lambda = " << fmt(r.wavelength1_nm, 0) << " nm: n = " << fmt(r.index1, 6)
              << ", f = " << fmt(r.focal1_mm) << " mm\n"
              << "lambda = " << fmt(r.wavelength2_nm, 0) << " nm: n = " << fmt(r.index2, 6)
              << ", f = " << fmt(r.focal2_mm) << " mm\n"
              << "focal shift (lambda2 - lambda1) = " << fmt(r.focal_shift_mm) << " mm\n";
    return 0;
}

int cmd_ray(const std::vector<std::string>& args) {
    const Flags flags = parse_flags(args, {"height", "radius", "thickness", "n"});
    const double height = required(flags, "height");
    const double radius = required(flags, "radius");
    const double thickness = required(flags, "thickness");
    const double n = required(flags, "n");
    const auto r = lens_optics::trace_biconvex_parallel(height, radius, thickness, n);
    std::cout << "Exact ray: height = " << fmt(height) << " mm, biconvex R = " << fmt(radius)
              << " mm, thickness = " << fmt(thickness) << " mm, n = " << fmt(n) << "\n";
    if (r.missed_lens) {
        std::cout << "ray missed the lens\n";
        return 0;
    }
    if (r.total_internal_reflection) {
        std::cout << "total internal reflection inside the lens\n";
        return 0;
    }
    for (std::size_t i = 0; i < r.points.size(); ++i) {
        std::cout << "point " << i << ": y = " << fmt(r.points[i].y)
                  << " mm, z = " << fmt(r.points[i].z) << " mm\n";
    }
    const double exit_angle = rad_to_deg(std::atan2(r.exit_direction.y, r.exit_direction.z));
    const double paraxial_f = lens_optics::lensmaker_focal_length(n, radius, -radius, 0.0);
    const auto paraxial = lens_optics::paraxial_thin_lens({height, 0.0}, paraxial_f);
    std::cout << "exit angle = " << fmt(exit_angle) << " deg\n"
              << "axis crossing z = " << fmt(r.axis_crossing_z_mm) << " mm\n"
              << "paraxial thin-lens f = " << fmt(paraxial_f)
              << " mm, paraxial theta = " << fmt(paraxial.theta_rad, 6) << " rad\n";
    return 0;
}

int cmd_sweep(const std::vector<std::string>& args) {
    const Flags flags = parse_flags(args, {"f", "start", "end", "step"});
    const double f = required(flags, "f");
    const double start = required(flags, "start");
    const double end = required(flags, "end");
    const double step = required(flags, "step");
    if (step <= 0.0 || end < start) {
        throw std::invalid_argument("sweep needs step > 0 and end >= start");
    }
    std::cout << "object_distance_mm,image_distance_mm,magnification,image_type\n";
    // Integer step count avoids floating-point drift in the do column.
    const long long steps = static_cast<long long>(std::llround((end - start) / step));
    for (long long i = 0; i <= steps; ++i) {
        const double do_mm = start + static_cast<double>(i) * step;
        const auto r = lens_optics::thin_lens(f, do_mm);
        std::cout << fmt(do_mm) << "," << fmt(r.image_distance_mm) << ","
                  << fmt(r.magnification) << "," << r.image_type << "\n";
    }
    return 0;
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc < 2) {
        print_usage(std::cerr);
        return 2;
    }
    const std::string command = argv[1];
    const std::vector<std::string> args(argv + 2, argv + argc);
    try {
        if (command == "--help" || command == "-h" || command == "help") {
            print_usage(std::cout);
            return 0;
        }
        if (command == "single") return cmd_single(args);
        if (command == "system") return cmd_system(args);
        if (command == "lensmaker") return cmd_lensmaker(args);
        if (command == "snell") return cmd_snell(args);
        if (command == "surface") return cmd_surface(args);
        if (command == "aperture") return cmd_aperture(args);
        if (command == "chromatic") return cmd_chromatic(args);
        if (command == "ray") return cmd_ray(args);
        if (command == "sweep") return cmd_sweep(args);
        std::cerr << "Error: unknown subcommand '" << command << "'\n";
        print_usage(std::cerr);
        return 2;
    } catch (const std::invalid_argument& error) {
        std::cerr << "Error: " << error.what() << "\n";
        return 2;
    }
}
