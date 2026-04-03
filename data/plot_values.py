#!/usr/bin/env python3
import os
from pathlib import Path
import matplotlib.pyplot as plt
import numpy as np


def load_numeric_rows(path: Path) -> np.ndarray:
    rows: list[list[float]] = []
    for line in path.read_text().splitlines():
        parts = line.split()
        if len(parts) != 3:
            continue
        try:
            rows.append([float(part) for part in parts])
        except ValueError:
            continue
    if not rows:
        raise ValueError(f"no numeric 3-column rows found in {path}")
    return np.array(rows, dtype=float)


def main() -> None:
    base_dir = Path(__file__).resolve().parent
    input_path = base_dir / "values.tsv"
    output_path = base_dir / "values_scatter.png"

    data = load_numeric_rows(input_path)
    distance = data[:, 0]
    phase_delta = data[:, 1] - data[:, 2]

    slope, intercept = np.polyfit(distance, phase_delta, 1)
    fit = slope * distance + intercept

    ss_res = np.sum((phase_delta - fit) ** 2)
    ss_tot = np.sum((phase_delta - np.mean(phase_delta)) ** 2)
    r_squared = 1 - ss_res / ss_tot
    order = np.argsort(distance)

    plt.figure(figsize=(7, 5), dpi=160)
    plt.scatter(distance, phase_delta, s=18, alpha=0.8, color="seagreen", label="phase0 - phase1")
    plt.plot(
        distance[order],
        fit[order],
        color="darkgreen",
        linewidth=2,
        label=f"delta = {slope:.4f}x + {intercept:.2f}\nR^2 = {r_squared:.4f}",
    )
    plt.xlabel("distance")
    plt.ylabel("phase0 - phase1")
    plt.title("Phase Delta With Linear Fit")
    plt.grid(True, alpha=0.25)
    plt.legend()
    plt.tight_layout()
    plt.savefig(output_path)

    print(f"delta_slope={slope:.10f}")
    print(f"delta_intercept={intercept:.10f}")
    print(f"delta_r2={r_squared:.10f}")
    print(f"plot={output_path}")


if __name__ == "__main__":
    main()
