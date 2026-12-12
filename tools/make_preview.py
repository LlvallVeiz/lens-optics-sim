#!/usr/bin/env python3
"""Build assets/preview.png from the real CLI sweep in examples/sweep_f50.csv.

The CSV is produced by:
    ./build/lens-optics sweep --f 50 --start 60 --end 300 --step 5
so every number plotted here comes from an actual run of the C++ program.
"""

import csv
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt

ROOT = Path(__file__).resolve().parent.parent
CSV_PATH = ROOT / "examples" / "sweep_f50.csv"
PNG_PATH = ROOT / "assets" / "preview.png"


def load_sweep():
    rows = []
    with CSV_PATH.open(newline="") as handle:
        for row in csv.DictReader(handle):
            rows.append(
                (
                    float(row["object_distance_mm"]),
                    float(row["image_distance_mm"]),
                    float(row["magnification"]),
                )
            )
    if not rows:
        raise SystemExit(f"no data rows in {CSV_PATH}")
    return rows


def main():
    rows = load_sweep()
    do = [r[0] for r in rows]
    di = [r[1] for r in rows]
    mag = [r[2] for r in rows]

    # Highlight the hand-checkable point do=150 -> di=75, m=-0.5 (f=50).
    highlight = min(rows, key=lambda r: abs(r[0] - 150.0))
    assert highlight == (150.0, 75.0, -0.5), f"unexpected sweep row: {highlight}"

    fig, axes = plt.subplots(1, 2, figsize=(10, 4.2), dpi=150)
    fig.suptitle("Thin lens f = 50 mm: object distance sweep (CLI output)", fontsize=12)

    axes[0].plot(do, di, color="#1f6feb", linewidth=2)
    axes[0].scatter([highlight[0]], [highlight[1]], color="#d62728", zorder=5)
    axes[0].annotate(
        "do=150 mm\ndi=75 mm",
        xy=(highlight[0], highlight[1]),
        xytext=(185, 150),
        arrowprops={"arrowstyle": "->", "color": "#d62728"},
        color="#d62728",
    )
    axes[0].axhline(50, color="gray", linestyle="--", linewidth=1)
    axes[0].text(215, 54, "f = 50 mm", ha="center", color="gray", fontsize=9)
    axes[0].set_xlabel("Object distance do (mm)")
    axes[0].set_ylabel("Image distance di (mm)")
    axes[0].set_title("Image distance")
    axes[0].grid(alpha=0.3)

    axes[1].plot(do, mag, color="#2ca02c", linewidth=2)
    axes[1].scatter([highlight[0]], [highlight[2]], color="#d62728", zorder=5)
    axes[1].annotate(
        "do=150 mm\nm=-0.5",
        xy=(highlight[0], highlight[2]),
        xytext=(195, -2.6),
        arrowprops={"arrowstyle": "->", "color": "#d62728"},
        color="#d62728",
    )
    axes[1].axhline(-1, color="gray", linestyle="--", linewidth=1)
    axes[1].text(292, -0.82, "m = -1 (do = 2f)", ha="right", color="gray", fontsize=9)
    axes[1].set_xlabel("Object distance do (mm)")
    axes[1].set_ylabel("Magnification m = -di/do")
    axes[1].set_title("Magnification")
    axes[1].grid(alpha=0.3)

    fig.tight_layout(rect=(0, 0, 1, 0.92))
    PNG_PATH.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(PNG_PATH)
    print(f"wrote {PNG_PATH} from {len(rows)} sweep rows; highlight={highlight}")


if __name__ == "__main__":
    main()
