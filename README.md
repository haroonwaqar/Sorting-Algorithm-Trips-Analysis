# Assignment 2: Sorting a Million Trips

Design and Analysis of Algorithms (DAA) — Problem-Based Learning (PBL) Assignment 2  
Default Random Seed: `2023231`

## Project Structure

- `include/trip.h` — `Trip` struct (`int64_t trip_id`, `int timestamp`, `int city_code`, `double fare`), verification helpers (`is_sorted_by_*`, `verify_record_integrity`), and `TimeoutError`.
- `include/dataset_generator.h`, `src/dataset_generator.cpp` — Seeded generator producing `10,000`, `100,000`, and `1,000,000` synthetic `Trip` records.
- `include/comparison_sorts.h`, `src/comparison_sorts.cpp` — Assignment 1 algorithms (`Insertion`, `Merge`, `Quick` with last-element pivot, `Heap` Sort) adapted to sort `Trip` records.
- `include/linear_sorts.h`, `src/linear_sorts.cpp` — Non-comparison sorting algorithms (`Counting Sort`, `LSD Radix Sort`, `Bucket Sort`) plus extra-memory calculation/measurement helpers.
- `src/test_correctness.cpp` — Automated correctness, 4-field integrity, and R2 stability tests.
- `src/demo_samples.cpp` — Outputs sample generated records and first/last 10 sorted records for R1–R4 to `results/demo_samples_output.txt`.
- `src/benchmark.cpp` — Runs 3-trial benchmarks with identical input copies, 5-minute DNF timeout, verification logging, and extra-memory tracking -> `results/results.csv` & `results/tables.md`.
- `scripts/plot_results.py` — Generates the four log-log PNG plots (`r1_trip_log_plot.png` to `r4_audit_report_plot.png`).
- `report.docx` — Complete Assignment 2 report

## Machine Built On

Darwin 27.0.0 arm64 | Apple M4 LLVM 21.0.0 (-O2 -std=c++17)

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

# 4. Generate the four log-log plots (requires matplotlib)
python3 scripts/plot_results.py
```

### Windows (MinGW-w64 `g++` on PATH)
```bat
build.bat
build\test_correctness.exe
build\demo_samples.exe
build\benchmark.exe
python scripts\plot_results.py
```
