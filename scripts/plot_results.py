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

MARKERS = ["o", "s", "^", "D", "v", "P", "*"]
DNF_MS = 300000.0  # 300 seconds = 300,000 ms timeout limit


def load_results(csv_path):
    """Returns {report_id: {algo_name: {"ok": [(size, ms)], "dnf": [size]}}}."""
    data = {rep_id: {} for rep_id, _, _ in REPORTS}
    with open(csv_path, newline="", encoding="utf-8") as f:
        reader = csv.DictReader(f)
        for row in reader:
            rep = row["Report"]
            algo = row["Algorithm"]
            size = int(row["Size"])
            if rep not in data:
                continue
            entry = data[rep].setdefault(algo, {"ok": [], "dnf": []})
            try:
                ms = float(row["AvgMs"])
                entry["ok"].append((size, ms))
            except ValueError:
                entry["dnf"].append(size)
    return data


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--out", default="results", help="Directory containing results.csv")
    args = parser.parse_args()

    csv_path = os.path.join(args.out, "results.csv")
    data = load_results(csv_path)

    for rep_id, title, filename in REPORTS:
        plt.figure(figsize=(9.5, 6.2))
        algos = data.get(rep_id, {})
        has_dnf = False

        for idx, (algo, entry) in enumerate(algos.items()):
            points = sorted(entry["ok"], key=lambda p: p[0])
            dnfs = sorted(entry["dnf"])
            if not points and not dnfs:
                continue

            xs = [p[0] for p in points]
            ys = [p[1] for p in points]
            line = plt.plot(
                xs,
                ys,
                marker=MARKERS[idx % len(MARKERS)],
                linewidth=2,
                markersize=7,
                label=algo,
            )
            color = line[0].get_color()

            if dnfs:
                has_dnf = True
                first_dnf = dnfs[0]
                if points:
                    plt.plot(
                        [xs[-1], first_dnf],
                        [ys[-1], DNF_MS],
                        linestyle="--",
                        linewidth=1.6,
                        color=color,
                        alpha=0.8,
                    )
                plt.scatter(
                    [first_dnf],
                    [DNF_MS],
                    marker="x",
                    s=110,
                    linewidths=2.5,
                    color="crimson",
                    zorder=6,
                    label=f"{algo} DNF (>300 s)",
                )
                plt.annotate(
                    f"{algo}: DNF (>300 s)",
                    xy=(first_dnf, DNF_MS),
                    xytext=(-130, -24),
                    textcoords="offset points",
                    fontsize=9,
                    fontweight="bold",
                    color="crimson",
                    arrowprops=dict(arrowstyle="->", color="crimson", lw=1.2),
                )

        if has_dnf:
            plt.axhline(
                DNF_MS,
                color="crimson",
                linestyle=":",
                linewidth=1.3,
                alpha=0.75,
                label="300 s timeout threshold",
            )

        plt.xscale("log")
        plt.yscale("log")
        plt.xlabel("Number of Trip Records n (log scale)")
        plt.ylabel("Average Execution Time in ms (log scale)")
        plt.title(title)
        plt.grid(True, which="both", linestyle="--", alpha=0.5)
        plt.legend(fontsize=8.5)
        plt.tight_layout()

        out_path = os.path.join(args.out, filename)
        plt.savefig(out_path, dpi=200)
        plt.close()
        print(f"Saved {out_path}")


if __name__ == "__main__":
    main()
