"""
Generates the four Assignment 2 log-log line plots (R1 to R4) from results/results.csv.

Usage:
    python3 scripts/plot_results.py
    python3 scripts/plot_results.py --out results
"""

import argparse
import csv
import os

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt

REPORTS = [
    ("R1", "R1: Trip Log (Sorted by timestamp)", "r1_trip_log_plot.png"),
    ("R2", "R2: City Report (Sorted by city_code, stable)", "r2_city_report_plot.png"),
    ("R3", "R3: Pricing Report (Sorted by fare)", "r3_pricing_report_plot.png"),
    ("R4", "R4: Audit Report (Sorted by trip_id)", "r4_audit_report_plot.png"),
]

MARKERS = ["o", "s", "^", "D", "v", "P"]


def load_results(csv_path):
    """Returns {report_id: {algo_name: [(size, avg_ms), ...]}}; DNF rows are skipped."""
    data = {rep_id: {} for rep_id, _, _ in REPORTS}
    with open(csv_path, newline="", encoding="utf-8") as f:
        reader = csv.DictReader(f)
        for row in reader:
            rep = row["Report"]
            algo = row["Algorithm"]
            size = int(row["Size"])
            if rep not in data:
                continue
            data[rep].setdefault(algo, [])
            try:
                ms = float(row["AvgMs"])
                data[rep][algo].append((size, ms))
            except ValueError:
                pass  # Skip "DNF"
    return data


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--out", default="results", help="Directory containing results.csv")
    args = parser.parse_args()

    csv_path = os.path.join(args.out, "results.csv")
    data = load_results(csv_path)

    for rep_id, title, filename in REPORTS:
        plt.figure(figsize=(9, 6))
        algos = data.get(rep_id, {})
        for idx, (algo, points) in enumerate(algos.items()):
            if not points:
                continue
            points.sort(key=lambda p: p[0])
            xs = [p[0] for p in points]
            ys = [p[1] for p in points]
            plt.plot(
                xs,
                ys,
                marker=MARKERS[idx % len(MARKERS)],
                linewidth=2,
                markersize=7,
                label=algo,
            )

        plt.xscale("log")
        plt.yscale("log")
        plt.xlabel("Number of Trip Records n (log scale)")
        plt.ylabel("Average Execution Time in ms (log scale)")
        plt.title(title)
        plt.grid(True, which="both", linestyle="--", alpha=0.5)
        plt.legend()
        plt.tight_layout()

        out_path = os.path.join(args.out, filename)
        plt.savefig(out_path, dpi=200)
        plt.close()
        print(f"Saved {out_path}")


if __name__ == "__main__":
    main()
