# Assignment 2: Sorting a Million Trips

Design and Analysis of Algorithms (DAA) — Problem-Based Learning (PBL) Assignment 2  
Default Random Seed: `2023231` (Group member roll number without `u`)

## Project Structure

- `include/trip.h` — `Trip` struct (`24` bytes: `int64_t trip_id`, `int timestamp`, `int city_code`, `double fare`), verification helpers (`is_sorted_by_*`, `verify_record_integrity`), and `TimeoutError`.
- `include/dataset_generator.h`, `src/dataset_generator.cpp` — Seeded generator producing `10,000`, `100,000`, and `1,000,000` synthetic `Trip` records (plus custom stress-test helper for What-If Case 1 and R1 robustness).
- `include/comparison_sorts.h`, `src/comparison_sorts.cpp` — Assignment 1 algorithms (`Insertion`, `Merge`, `Quick` with last-element pivot + tail-call stack bound, `Heap` Sort) adapted to sort `Trip` records.
- `include/linear_sorts.h`, `src/linear_sorts.cpp` — Non-comparison sorting algorithms (`Counting Sort`, `LSD Radix Sort`, `Bucket (Vec)`, and `Bucket (Flat)`) plus extra-memory calculation/measurement helpers.
- `src/test_step1.cpp`, `src/test_correctness.cpp` — Automated dataset, correctness, 4-field integrity, and R2 stability tests.
- `src/demo_samples.cpp` — Outputs sample generated records and first/last 10 sorted records for R1–R4 to `results/demo_samples_output.txt`.
- `src/benchmark.cpp` — Runs 3-trial benchmarks with identical input copies, 5-minute DNF timeout, verification logging, extra-memory tracking (in `MiB`), and extra experiments (A4 What-If Case 1, A5 pipeline totals, A6 R1 robustness) -> `results/results.csv`, `results/tables.md`, `results/extra_experiments.md`, `results/verification_log.txt`.
- `scripts/plot_results.py` — Generates the four log-log PNG plots (`r1_trip_log_plot.png` to `r4_audit_report_plot.png`), including DNF markers.
- `report.md`, `report.docx` — Complete Assignment 2 report containing all 10 required sections.
- `requirements.txt`, `.gitignore` — Python dependencies (`matplotlib>=3.5`) and ignore rules.

## Build & Run

### macOS / Linux
```sh
chmod +x build.sh
./build.sh

# 1. Verify dataset generation, correctness, integrity, and stability
./build/test_step1
./build/test_correctness

# 2. Generate sample first/last 10 records for report screenshots
./build/demo_samples

# 3. Run full benchmarks (n = 10,000, 100,000, 1,000,000; 3 trials; 5-min DNF)
./build/benchmark

# 4. Generate the four log-log plots
python3 scripts/plot_results.py
```

### Windows (MinGW-w64 `g++` on PATH)
```bat
build.bat
build\test_step1.exe
build\test_correctness.exe
build\demo_samples.exe
build\benchmark.exe
python scripts\plot_results.py
```
