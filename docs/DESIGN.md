# Design notes

## Layout

One small module per physical topic, each a header in
`include/lens_optics/` plus an implementation in `src/`:

| Module | Responsibility |
| --- | --- |
| `types.hpp` | Sign-convention documentation, angle helpers, input validation |
| `thin_lens` | Thin-lens equation, magnification, image classification |
| `lensmaker` | Focal length from radii / index / thickness |
| `system` | Two-lens sequential imaging + ABCD matrices + EFL |
| `refraction` | Snell's law, TIR, single spherical surface |
| `aperture` | f-number, numerical aperture, Airy disk |
| `chromatic` | Cauchy dispersion, focal shift |
| `ray` | Paraxial (y, theta) rays + exact spherical-surface tracing |
| `main.cpp` | CLI: flag parsing, formatting, exit codes |

## Decisions

- **No external dependencies.** C++17 standard library only; the build is a
  single `g++` invocation per binary via the Makefile. Python + matplotlib
  are used only to render the README preview from CLI CSV output.
- **One sign convention, written down.** It lives in `types.hpp`, the README,
  and `docs/RESEARCH.md`, because convention mix-ups are the classic optics
  bug. Every module follows it; there is no per-module variation.
- **Infinity is a value, not an error.** `do = f` legitimately images at
  infinity, so results carry `image_at_infinity` plus `+inf` distances
  instead of throwing. Genuinely invalid input (`f = 0`, `do <= 0`,
  non-numeric flags) throws `std::invalid_argument`, which the CLI turns
  into `Error: ...` on stderr with exit code 2.
- **Validation at the library boundary.** Each public function checks its
  own inputs, so the CLI and the tests get identical behaviour and the
  library is safe to reuse without the CLI's parsing layer.
- **Flat surfaces are `R = inf`.** `1/R` is then 0, which keeps the
  lensmaker formula branch-free for plano-convex/concave lenses.
- **Exact ray trace is deliberately narrow.** One symmetric biconvex lens,
  2D meridional plane, vector Snell refraction, TIR and miss detection.
  That is enough to demonstrate spherical aberration against the paraxial
  result without pretending to be a general optical design package.
- **Tests are hand-computed.** Every expected value in
  `tests/test_main.cpp` is derived in a comment from the formulas, not
  copied from program output, so a sign error in the implementation cannot
  silently become the expected value.
- **Preview is generated, not drawn.** `tools/make_preview.py` plots
  `examples/sweep_f50.csv`, which is verbatim stdout of the CLI `sweep`
  subcommand, and asserts the highlighted row is exactly
  `do=150, di=75, m=-0.5` before plotting.
