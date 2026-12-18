# Assignment 2: Sorting a Million Trips

**Course:** Design and Analysis of Algorithms (DAA)  
**Group Members:** Abdur Rehman (`2023054`), Haroon Waqar (`2023231`), Mustafa Avais (`2023564`)  
**Random Seed:** `2023231` (roll number without `u`)

---

## 1. Problem Understanding

A ride-hailing company generates approximately 1,000,000 trip records daily and runs a nightly batch job on a **memory-constrained server** within a **fixed time window**. Rather than sorting standalone integers (as in Assignment 1), every algorithm must sort complete `Trip` structs while keeping all four fields bound together without losing, duplicating, or mixing fields.

### Record Schema & Field Properties

| Field | Type | Range / Distribution | Existing Order & Key Properties |
|---|---|---|---|
| `trip_id` | `int64_t` | Unique 10-digit integers (`1,000,000,000`–`9,999,999,999`) | Unordered; exceeds 32-bit `int` max (`2.14B`), requires 64-bit integer; huge key range (`k ≈ 9 × 10⁹`). |
| `timestamp` | `int` | Seconds in a day (`0`–`86,399`) | **Nearly sorted**: generated non-decreasing, with ~1% of records moved by ≤ 100 positions. Many duplicate timestamps exist at `n = 10⁶` (~11.6 trips/sec). |
| `city_code` | `int` | Uniform random integers in `1`–`50` | Very small bounded domain (`k = 50`). **Stability required** for R2. |
| `fare` | `double` | Uniform real values in `150.00`–`5000.00` (2 decimal places) | Uniform distribution; exact discrete representation in integer *paisas* (`15,000`–`500,000`). |

### Reports & Constraints
- **R1 (Trip log):** Sort all records by `timestamp`.
- **R2 (City report):** Sort all records by `city_code`, assuming R1 has already been produced. **Within each city, trips must remain in `timestamp` order**, so R2 **requires a stable sorting algorithm**.
- **R3 (Pricing report):** Sort all records by `fare`.
- **R4 (Audit report):** Sort all records by `trip_id`.
- **Assumptions made:**
  1. Each `Trip` struct is 24 bytes (`sizeof(Trip) == 24`: `int64_t` + `int` + `int` + `double`). At `n = 1,000,000`, the input array alone occupies `22.8882 MiB` (`24,000,000` bytes).
  2. For R2, the input passed to every candidate algorithm is the already-sorted R1 output (`timestamp` ascending).
  3. Fares have 2 decimal places (`0.01 PKR` resolution), allowing exact lossless integer conversion via `fare_to_paisas(t) = llround(t.fare × 100.0)` when using Counting Sort or Radix Sort.

---

## 2. Proposed Solution

Comparison-based sorting algorithms cannot run faster than `Ω(n log n)` in the worst case because each pairwise comparison provides at most one bit of information in a decision tree. Non-comparison algorithms (Counting Sort, Radix Sort, and Bucket Sort) bypass this `Ω(n log n)` lower bound by exploiting numeric key values, bounded key ranges, digit representations, and uniform distributions rather than relying solely on comparisons.

| Report | Proposed Algorithm | Time (`n = 10⁶`) | Extra Memory (`n = 10⁶`) | Stable? | Main Reason |
|---|---|---|---|---|---|
| **R1** (`timestamp`) | **Insertion Sort** | `O(n + I)` ≈ `O(n)` (`1.6390 ms`) | `O(1)` (`0.0000 MiB`, 24 B) | Yes | With ~1% of records displaced by ≤ 100 positions, inversions `I ≤ 100 × 0.01n = n`, giving linear work and zero extra array; **Counting Sort** (`3.6434 ms`, `k = 86,400`) is the safe fallback. |
| **R2** (`city_code`) | **Counting Sort** | `Θ(n + k)`, `k = 50` (`1.9790 ms`) | `O(n + k)` (`22.8884 MiB`) | Yes | Tiny key range (`k = 50` counts = 200 B); right-to-left placement strictly preserves `timestamp` order from R1 and runs **25.7× faster** than Merge Sort. |
| **R3** (`fare`) | **Counting Sort** (on paisas, `k = 485,001`) | `Θ(n + k)` (`5.2752 ms`) | `O(n + k)` (`24.7383 MiB`) | Yes | Converting 2-decimal fares (`150.00`–`5000.00`) to integer paisas (`15,000`–`500,000`) enables a single-pass stable Counting Sort that beats LSD Radix (`7.3967 ms`), Flat Bucket (`9.3126 ms`), and Quick Sort (`72.1388 ms`). |
| **R4** (`trip_id`) | **Flat-Array Bucket Sort** (`Bucket (Flat)`) | `O(n)` expected (`9.6343 ms`) | `O(n)` (`30.5176 MiB`) | Yes | Uniformly random 10-digit IDs distribute ~1 record per bucket across a single contiguous buffer (`9.6343 ms` vs `93.4974 ms` for vector-of-vectors Bucket Sort and `12.8798 ms` for 5-pass LSD Radix Sort). |

### Detailed Report Justifications & Fallbacks
- **R1 (`timestamp`):** Insertion Sort runs in `O(n + I)` time, where `I` is the number of inversions in the input. Because ~1% of records arrive late by at most 100 positions, `I ≤ 100 × 0.01n = n`, so Insertion Sort performs `O(n)` work in-place (`1.6390 ms`, `0.0000 MiB` extra memory). Its worst case is `O(n²)` if late arrivals exceed that bound. Therefore, **Counting Sort** (guaranteed `Θ(n + k)` with `k = 86,400`, `3.6434 ms`, `23.2178 MiB`) is the safe fallback—confirmed by our A6 robustness stress test (1% displaced up to 1,000 positions at `n = 1,000,000`), where Insertion Sort slowed to `4.4045 ms` while Counting Sort held steady at `3.8332 ms`. Last-pivot Quick Sort degrades to `O(n²)` and hits the 300 s `DNF` limit at `n = 1,000,000`.
- **R2 (`city_code`):** Counting Sort (`1.9790 ms`) and LSD Radix Sort (`2.4825 ms`) are both stable and `O(n)`. Plain **Quick Sort** and **Heap Sort** are unstable by themselves and scramble `timestamp` ties (confirmed in `test_correctness`); while they could be made stable by sorting a composite `(city_code, original_index)` key, that adds index-storage and comparison overhead, so they were excluded as plain algorithms.
- **R3 (`fare`):** Counting Sort on integer paisas (`5.2752 ms`, `24.7383 MiB`) wins at `n = 1,000,000` because a single linear pass over `k = 485,001` bins (`1.85 MiB` count array) beats 3-pass LSD Radix Sort (`7.3967 ms`, `22.8892 MiB`) and Flat-Array Bucket Sort (`9.3126 ms`, `30.5176 MiB`). If memory is tight, **Quick Sort** (`72.1388 ms`, `0.0012 MiB`) or **Heap Sort** (`135.3823 ms`, `0.0000 MiB`) avoid the `22.89–24.74 MiB` buffer.
- **R4 (`trip_id`):** Counting Sort is impossible (`k ≈ 9 × 10⁹` would need ~`33.5 GiB` for counts alone). **Flat-Array Bucket Sort** (`9.6343 ms`, `30.5176 MiB`) exploits the uniform distribution of 10-digit IDs to beat 5-pass **LSD Radix Sort** (`12.8798 ms`, `22.8892 MiB`), **Quick Sort** (`62.8178 ms`, `0.0012 MiB`), **Merge Sort** (`80.9320 ms`, `11.4453 MiB`), and **Heap Sort** (`117.0522 ms`, `0.0000 MiB`). Note that LSD Radix Sort uses `7.63 MiB` less extra memory than Flat-Array Bucket Sort and does not depend on uniform ID distribution.

### Total Runtime Comparison & Team Lead's Question
> *"Can we use one algorithm for all four reports, or should each report use a different one?"*

**Total Time at `n = 1,000,000` for `R1 + R2 + R3 + R4` (from measured benchmark results):**

| Strategy | R1 (ms) | R2 (ms) | R3 (ms) | R4 (ms) | Total (ms) |
|---|---:|---:|---:|---:|---:|
| **Tailored Pipeline** (Insertion / Counting / Counting / Bucket Flat) | 1.6390 | 1.9790 | 5.2752 | 9.6343 | **18.5275** |
| **Single Algorithm: LSD Radix Sort** (all 4 reports) | 10.9163 | 2.4825 | 7.3967 | 12.8798 | **33.6753** |
| **Single Algorithm: Merge Sort** (weak comparison baseline) | 17.6514 | 50.7794 | 95.8914 | 80.9320 | **245.2541** |

**Answer & Final Recommendation:**
Using a single algorithm **is** feasible and clean: **LSD Radix Sort** is stable, works on all four reports without losing timestamp order in R2, and finishes all four `1,000,000`-record reports in **`33.6753 ms`** total. (**Merge Sort** also satisfies correctness and stability across all four reports, taking `245.2541 ms` total as a weak comparison-based baseline.)

Our **tailored pipeline** finishes all four reports in **`18.5275 ms`** (`15.15 ms` faster than single-algorithm LSD Radix Sort), mostly because **Insertion Sort** exploits R1's nearly sorted timestamps (`1.64 ms` vs `10.92 ms` with `0 MiB` extra space) and **Counting Sort** exploits R2's tiny `k = 50` range and R3's bounded paisa range. Because all four reports together take only tens of milliseconds on `1,000,000` records, **memory footprint and robustness against data drift matter as much as raw speed**.

**Final Recommendation:** Use the **tailored pipeline** (`Insertion` for R1 with `Counting` fallback if delays grow, `Counting` for R2, `Counting` on paisas for R3, and `Bucket (Flat)` or `LSD Radix` for R4), reusing a single `~23–31 MiB` auxiliary buffer sequentially across R2–R4; or choose **LSD Radix Sort across R2–R4 (or all four)** if operational simplicity and distribution immunity are prioritized.

---

## 3. Algorithms Learned

Comparison-based sorting requires `Ω(n log n)` comparisons in the worst case because every comparison only resolves a binary branch. Counting Sort, Radix Sort, and Bucket Sort achieve `O(n)` linear time by inspecting numeric key values, bounded ranges, or digits directly instead of comparing pairs of elements.

### 3.1 Counting Sort
Counting Sort counts how many times each integer key appears within a known range `[min, max]` of size `k`. Prefix sums convert those counts into ending array indices. Scanning the input **from right to left** and decrementing `count[key]` places equal keys in their original relative order, making Counting Sort **stable**.
- **Worked Example** (sorting `(city, ts)` pairs `[(2, 10), (1, 15), (2, 20), (1, 30)]`, `k = 2`):
  1. Counts for cities `1..2`: `count = [2, 2]`.
  2. Prefix sums: `count = [2, 4]`.
  3. Backward scan: `(1, 30)` → index `1`; `(2, 20)` → index `3`; `(1, 15)` → index `0`; `(2, 10)` → index `2`.
  4. Output: `[(1, 15), (1, 30), (2, 10), (2, 20)]` (timestamp order preserved).
- **Complexity:** Time `Θ(n + k)`; Extra Space `Θ(n + k)`.

### 3.2 Radix Sort (LSD, Base 256)
Least-Significant-Digit (LSD) Radix Sort breaks non-negative integer keys into `d` fixed-width digits in base `b` (we use `b = 256`, i.e., 1 byte per pass) and runs **stable Counting Sort** from least significant digit to most significant digit. Because each pass is stable, lower-digit ordering is preserved whenever higher digits tie.
- **Worked Example** (base-10 `trip_id` suffixes `[429, 125, 421, 105]`, `d = 3`):
  1. Ones digit: `[421, 125, 105, 429]`
  2. Tens digit: `[105, 421, 125, 429]`
  3. Hundreds digit: `[105, 125, 421, 429]`
- **Complexity:** Time `Θ(d(n + b))`; Extra Space `Θ(n + b)`. For `b = 256`: `d = 1` pass for `city_code` (`1..50`), `d = 3` passes for `timestamp` and `fare` (paisas), and `d = 5` passes for 10-digit `trip_id`.

### 3.3 Bucket Sort (Vector-of-Vectors and Flat-Array Variants)
Bucket Sort assumes keys are uniformly distributed over `[min, max]`. It divides the interval into `n` equal-width buckets using bucket index `floor((x − min) / (max − min + ε) × n)` (clamped to `[0, n − 1]`), distributes elements into their buckets, sorts each non-empty bucket with **Insertion Sort**, and collects the buckets in order.
- **Worked Example** (`n = 4` buckets over `[0.0, 1.0]` for `[0.78, 0.17, 0.39, 0.26]`):
  1. Indices via `floor((x − 0.0) / (1.0 + ε) × 4)`: `0.78 → 3`, `0.17 → 0`, `0.39 → 1`, `0.26 → 1`.
  2. Bucket 0: `[0.17]`; Bucket 1: `[0.39, 0.26]` → Insertion Sort → `[0.26, 0.39]`; Bucket 2: `[]`; Bucket 3: `[0.78]`.
  3. Concatenate: `[0.17, 0.26, 0.39, 0.78]`.
- **Implementation Variants Tested:**
  - `Bucket (Vec)`: `vector<vector<Trip>>` with `n` dynamic buckets (CLRS textbook layout).
  - `Bucket (Flat)`: counts elements per bucket, computes prefix sums into `bounds[n + 1]`, scatters records stably into one contiguous `output[n]` array, and runs Insertion Sort on each slice `[bounds[b], bounds[b + 1])`.
- **Complexity:** Average Time `Θ(n)` when uniform; Worst-case Time `Θ(n²)` if clustered in one bucket; Extra Space `Θ(n)` (`30.5176 MiB` fixed for `Bucket (Flat)` vs `47.4–49.5 MiB` with dynamic vector overhead for `Bucket (Vec)` at `n = 10⁶`).

---

## 4. Experimental Design

- **Main Dataset Generation (`dataset_generator.cpp`):**
  - The main dataset uses **`seed = 2023231`** (`DEFAULT_SEED`). For each size `n` (`10,000`, `100,000`, `1,000,000`), **3 independent trial datasets** are generated using `seed + t` (`t = 0, 1, 2`) with `std::mt19937_64`.
  - Extra stress tests (A4 What-If Case 1 with `city_code` `1..1,000,000` and A6 R1 robustness with late shifts up to `1,000`) use separate seeds (`seed + 100 + t` and `seed + 200 + t`) so the main assignment dataset remains untouched.
  - Verified in `test_step1` and `test_correctness` for unique 10-digit `trip_id`s, ~1% `timestamp` displacement (`≤ 100` positions), `[1, 50]` `city_code`, `[150.00, 5000.00]` 2-decimal `fare`, 4-field record integrity, and R2 stability.
- **Algorithms Tested per Report:**
  - **R1:** `Insertion`, `Counting`, `Radix`, `Merge`, `Heap`, `Quick` (last-element pivot).
  - **R2 (input = R1):** `Counting`, `Radix`, `Merge`, `Insertion` (plain `Quick` and `Heap` were excluded after `test_correctness` confirmed they violate R2 stability).
  - **R3:** `Counting` (paisas), `Radix`, `Bucket (Flat)`, `Bucket (Vec)`, `Quick`, `Merge`, `Heap`.
  - **R4:** `Radix`, `Bucket (Flat)`, `Bucket (Vec)`, `Quick`, `Merge`, `Heap`.
- **Timing, Stack Safety, and Memory Measurement (`benchmark.cpp`):**
  - Machine: `Darwin 27.0.0 arm64 | Apple LLVM 21.0.0 (-O2 -std=c++17)`.
  - Every candidate algorithm sorts an **identical copy** of each trial array (`work = inputs[t]`).
  - Before the **3 timed trials**, each algorithm performs **1 untimed warm-up run** on a copy of trial `0` so the CPU frequency and cache state are warmed up.
  - Only the sorting call is timed (`std::chrono::steady_clock`); **5-minute (`300 s`) DNF limit** per single run.
  - For **Quick Sort** (last-element pivot) on R1 at `n = 1,000,000`: tail-call elimination recurses into the smaller partition first, bounding stack depth to `O(log n)` so it does not crash from stack overflow and instead cleanly records `DNF` at `300 s` due to `O(n²)` runtime.
  - Extra memory beyond the input vector `A` is reported consistently in **MiB** (`bytes / 1,048,576`): computed analytically for fixed-buffer sorts and measured directly from allocated vector capacities for `Bucket (Vec)`.

---

## 5. Results

### R1: Trip Log (`timestamp`)

| Records (`n`) | Insertion | Counting | Radix | Merge | Heap | Quick |
|---:|---:|---:|---:|---:|---:|---:|
| 10,000 | **0.0176 ms** | 0.0498 ms | 0.0733 ms | 0.1334 ms | 0.4780 ms | 32.0064 ms |
| 100,000 | **0.1604 ms** | 0.2398 ms | 0.7682 ms | 1.4322 ms | 4.8091 ms | 3325.2356 ms |
| 1,000,000 | **1.6390 ms** | 3.6434 ms | 10.9163 ms | 17.6514 ms | 54.4432 ms | DNF |

| Extra Memory (`n = 10⁶`) | 0.0000 MiB | 23.2178 MiB | 22.8892 MiB | 11.4453 MiB | 0.0000 MiB | 0.0012 MiB |
|---|---:|---:|---:|---:|---:|---:|

![R1 Trip Log Plot](file:///Users/haroon/Developer/DAA_Sorting_Algorithm_2/assignment2-sorting-trips/results/r1_trip_log_plot.png)

### R2: City Report (`city_code`, input = R1, stable)

| Records (`n`) | Counting | Radix | Merge | Insertion |
|---:|---:|---:|---:|---:|
| 10,000 | **0.0151 ms** | 0.0184 ms | 0.3639 ms | 14.9393 ms |
| 100,000 | **0.1553 ms** | 0.2047 ms | 4.5443 ms | 1555.9602 ms |
| 1,000,000 | **1.9790 ms** | 2.4825 ms | 50.7794 ms | 156883.4679 ms |

| Extra Memory (`n = 10⁶`) | 22.8884 MiB | 22.8892 MiB | 11.4453 MiB | 0.0000 MiB |
|---|---:|---:|---:|---:|

![R2 City Report Plot](file:///Users/haroon/Developer/DAA_Sorting_Algorithm_2/assignment2-sorting-trips/results/r2_city_report_plot.png)

### R3: Pricing Report (`fare`)

| Records (`n`) | Counting | Radix | Bucket (Flat) | Bucket (Vec) | Quick | Merge | Heap |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 10,000 | 0.1450 ms | **0.0520 ms** | 0.0563 ms | 0.3814 ms | 0.4575 ms | 0.5854 ms | 0.6720 ms |
| 100,000 | **0.3935 ms** | 0.5337 ms | 0.6837 ms | 4.8111 ms | 6.1912 ms | 8.3047 ms | 9.7806 ms |
| 1,000,000 | **5.2752 ms** | 7.3967 ms | 9.3126 ms | 96.6262 ms | 72.1388 ms | 95.8914 ms | 135.3823 ms |

| Extra Memory (`n = 10⁶`) | 24.7383 MiB | 22.8892 MiB | 30.5176 MiB | 49.4989 MiB | 0.0012 MiB | 11.4453 MiB | 0.0000 MiB |
|---|---:|---:|---:|---:|---:|---:|---:|

![R3 Pricing Report Plot](file:///Users/haroon/Developer/DAA_Sorting_Algorithm_2/assignment2-sorting-trips/results/r3_pricing_report_plot.png)

### R4: Audit Report (`trip_id`)

| Records (`n`) | Radix | Bucket (Flat) | Bucket (Vec) | Quick | Merge | Heap |
|---:|---:|---:|---:|---:|---:|---:|
| 10,000 | 0.0993 ms | **0.0574 ms** | 0.3570 ms | 0.3804 ms | 0.4865 ms | 0.5705 ms |
| 100,000 | 0.9725 ms | **0.7699 ms** | 4.2972 ms | 5.1247 ms | 6.4918 ms | 8.6200 ms |
| 1,000,000 | 12.8798 ms | **9.6343 ms** | 93.4974 ms | 62.8178 ms | 80.9320 ms | 117.0522 ms |

| Extra Memory (`n = 10⁶`) | 22.8892 MiB | 30.5176 MiB | 47.4070 MiB | 0.0012 MiB | 11.4453 MiB | 0.0000 MiB |
|---|---:|---:|---:|---:|---:|---:|

![R4 Audit Report Plot](file:///Users/haroon/Developer/DAA_Sorting_Algorithm_2/assignment2-sorting-trips/results/r4_audit_report_plot.png)

### Why Vector-of-Vectors Bucket Sort Scales Worse Than Linear
Although `Bucket (Vec)` is asymptotically `Θ(n)`, at `n = 1,000,000` it creates `1,000,000` separate `std::vector<Trip>` objects (`22.89 MiB` just for empty headers) and triggers ~`632,000` individual dynamic heap allocations for non-empty buckets (`47.4–49.5 MiB` total). That causes heavy allocator overhead, pointer chasing, and CPU cache misses—causing runtime to jump **20×–22×** from `100,000` (`4.30–4.81 ms`) to `1,000,000` (`93.50–96.63 ms`) instead of `10×`. Replacing dynamic buckets with `Bucket (Flat)` eliminates every per-bucket heap allocation and keeps all records in one contiguous array, dropping `1,000,000`-record runtime by **10.4×** in R3 (`9.3126 ms`) and **9.7×** in R4 (`9.6343 ms`) while cutting extra memory to `30.5176 MiB`.

### Additional Robustness Check (R1 Hardened Dataset, `n = 1,000,000`)
To test R1 sensitivity when late records exceed the 100-position bound (1% displaced up to 1,000 positions):

| Algorithm | Avg Time (ms) | Extra Memory (MiB) | Stable? |
|---|---:|---:|---|
| Insertion Sort | 4.4045 | 0.0000 MiB | Yes |
| Counting Sort (`k = 86,400`) | 3.8332 | 23.2178 MiB | Yes |

Counting Sort stays invariant to displacement and overtakes Insertion Sort once late arrivals reach ~1,000 positions.

---

## 6. What-If Analysis

1. **Case 1: `city_code` expands from `1..50` to `1..1,000,000` (delivery zones).**
   - **Measured benchmark at `n = k = 1,000,000` (input = R1):**
     - **Counting Sort (`k = 1,000,000`):** `5.4984 ms`, `26.7029 MiB` extra memory, stable.
     - **LSD Radix Sort (3-pass base 256):** `7.5634 ms`, `22.8892 MiB` extra memory, stable.
   - **Analysis:** At `n = k = 1,000,000`, Counting Sort is still `Θ(n + k) = Θ(n)` and **remains faster than 3-pass Radix Sort (`5.50 ms` vs `7.56 ms`)** because one pass over the data beats three passes, costing only `3.81 MiB` extra for the `1,000,000`-int count array. Counting Sort only becomes a problem when **`k ≫ n`** (e.g., smaller batches on huge zone IDs, or `k = 10⁸+` where the count array wastes gigabytes) or when a larger `count` array exceeds L3 cache and hurts locality.
   - **Recommendation:** Keep **Counting Sort** at `k = n = 1,000,000` for speed (if `26.70 MiB` fits), and switch R2 to **3-pass LSD Radix Sort** once `k` grows significantly larger than `n` or cache/memory budget tightens.

2. **Case 2: Fares are skewed—80% of trips cost less than PKR 500.**
   - With 80% of `n` trips spread across `[150.00, 500.00)` (the lowest ~7.2% of `[150.00, 5000.00]`), the average bucket in that region holds `0.8n / 0.072n ≈ 11.1` records instead of `1`. Sorting 11 records with Insertion Sort is still cheap (~55 comparisons per bucket), so Bucket Sort only degrades noticeably toward `O(n²)` under much heavier clustering (for example, if almost all rides cost nearly the exact same base fare like PKR 150–160).
   - **Impact on our R3 choice:** Our proposed **Counting Sort on integer paisas** (and **LSD Radix Sort** as the lower-memory alternative) depend only on the key range and digit count—they are **completely unaffected by value skew** and keep the same `~5.28 ms` / `~7.40 ms` runtime.

3. **Case 3: Available memory is cut by half.**
   - At `n = 1,000,000`, the input vector itself occupies `22.89 MiB`. `Bucket (Vec)` (`49.50 MiB`), `Bucket (Flat)` (`30.52 MiB`), `Counting` (`22.89–24.74 MiB`), and `Radix` (`22.89 MiB`) may no longer fit if free RAM cannot hold a second `22.89 MiB` array of full `Trip` structs.
   - **Memory-saving alternatives:**
     - **Sort `(key, index)` pairs:** Sort a compact array of `(key, uint32_t original_idx)` pairs (e.g., `8 bytes` per entry for `city_code`/`fare` = `7.63 MiB`, or `12–16 bytes` for 64-bit `trip_id`) instead of copying 24-byte `Trip` structs, then apply the resulting permutation in place.
     - **In-place MSD Radix Sort (American Flag Sort):** Works in place (`O(b)` extra space for `256` counters, `< 4 KiB`) for R3/R4 when stability is not needed.
     - **Existing low-memory fallbacks:** R1 (**Insertion Sort**) already uses `0.0000 MiB`; R2 (must be stable) can fall back to **Merge Sort** (`11.4453 MiB` half-buffer); R3 and R4 can fall back to **Heap Sort** (`0.0000 MiB`, guaranteed `O(n log n)`) or **Quick Sort** (`0.0012 MiB` stack).

4. **Case 4: Daily data grows to `100,000,000` records (`10⁸`).**
   - At `10⁸` records, the input array alone requires `2,288.82 MiB` (`2.24 GiB`). Even before external I/O, ideal linear extrapolations (`100×` the measured `1M` timings—assuming RAM were large enough; real times will be worse due to L3 cache misses, TLB pressure, and disk I/O) give:
     - **Insertion Sort (R1, assuming ≤ 100-pos delays):** `~164 ms` (`0 MiB` extra) if the array fits in RAM; otherwise external sliding-window merge.
     - **Counting Sort (R2 / R3):** `~198 ms` (R2) and `~528 ms` (R3) extrapolated, but requires another `2.24 GiB` output buffer (`~4.47 GiB` total). For **R2 specifically**, an external implementation is a **single stable streaming pass** that appends each record directly into 50 output city files on disk—**no k-way merge is needed** and `timestamp` order from R1 is preserved automatically.
     - **Bucket Sort (`Bucket (Vec)` vs `Bucket (Flat)`):** Creating `100,000,000` individual `std::vector` buckets in `Bucket (Vec)` incurs enormous memory overhead (`~2,289 MiB` just for empty vector headers plus `~2,450+ MiB` for stored elements—over `4.6 GiB` extra), making it completely impractical. Even `Bucket (Flat)` requires `~3,052 MiB` (`2.98 GiB`) extra beyond the `2.24 GiB` input.
     - **LSD Radix Sort / Out-of-Core Strategy:** Extrapolates to `~1,288 ms` (`1.29 s`) for R4 in-RAM, requiring `~2.24 GiB` extra. On a limited-memory batch server at `10⁸` records, R3 and R4 should switch to **external sorting**: either **External k-way Merge Sort** (sort RAM-sized blocks in memory, then merge from disk) or **External Partitioned MSD Radix / Bucket Sort** (partition records into range-based disk files by leading digits, then sort each partition in RAM).

---

## 7. Language, Tools and Instructions to Run the Code

- **Language & Libraries:** C++17 (`<vector>`, `<chrono>`, `<random>`, `<unordered_set>`, `<filesystem>`) compiled with `g++ -O2 -Wall -Wextra -std=c++17`; no built-in sorting (`std::sort`, `std::stable_sort`) was used. Plots generated with Python 3 + `matplotlib`.
- **Build & Run (macOS / Linux):**
  ```sh
  cd assignment2-sorting-trips
  chmod +x build.sh
  ./build.sh
  ./build/test_step1
  ./build/test_correctness
  ./build/demo_samples
  ./build/benchmark
  python3 scripts/plot_results.py
  ```
- **Build & Run (Windows with MinGW-w64 `g++`):**
  ```bat
  cd assignment2-sorting-trips
  build.bat
  build\test_correctness.exe
  build\demo_samples.exe
  build\benchmark.exe
  python scripts\plot_results.py
  ```

---

## 8. Sample Outputs & Verification Evidence

Full generated/sorted sample outputs (first and last 10 records for raw input and R1–R4 at `n = 10,000`, `seed = 2023231`) are saved in [demo_samples_output.txt](file:///Users/haroon/Developer/DAA_Sorting_Algorithm_2/assignment2-sorting-trips/results/demo_samples_output.txt) and verification logs across all 3 trials of all sizes in [verification_log.txt](file:///Users/haroon/Developer/DAA_Sorting_Algorithm_2/assignment2-sorting-trips/results/verification_log.txt).

Excerpt from `demo_samples_output.txt`:
```text
GENERATED UNSORTED DATASET (n = 10000)
  First 3: [0] Trip{id=7544568866, ts=   98, city=34, fare=1801.13}
           [1] Trip{id=3309476929, ts=  236, city=38, fare=3442.52}
           [2] Trip{id=1238481407, ts=    7, city=49, fare=4107.81}

R1: TRIP LOG (Insertion Sort) -> is_sorted_by_timestamp = True | integrity = True
  First 3: [0] Trip{id=1238481407, ts=    7, city=49, fare=4107.81}
           [1] Trip{id=9726552198, ts=   20, city=33, fare=1126.31}
  Last 2:  [9998] Trip{id=4305360479, ts=86386, city=49, fare=2522.13}
           [9999] Trip{id=8976925584, ts=86393, city=15, fare=3296.62}

R2: CITY REPORT (Counting Sort; input = R1) -> is_sorted_by_city_then_timestamp = True | integrity = True
  First 3: [0] Trip{id=7330463136, ts=  232, city= 1, fare=1821.19}
           [1] Trip{id=8923692938, ts= 3516, city= 1, fare=1750.11}
  Last 2:  [9998] Trip{id=3409467909, ts=85904, city=50, fare=4831.74}
           [9999] Trip{id=6491211178, ts=86313, city=50, fare=2589.24}

R3: PRICING REPORT (Counting Sort on paisas) -> is_sorted_by_fare = True | integrity = True
  First 2: [0] Trip{id=1784794869, ts=38172, city=30, fare= 150.58}
           [1] Trip{id=8829972398, ts=71194, city=46, fare= 150.71}
  Last 2:  [9998] Trip{id=8104826824, ts=67294, city=39, fare=4999.02}
           [9999] Trip{id=7041986031, ts=69150, city=20, fare=4999.33}

R4: AUDIT REPORT (Flat-Array Bucket Sort on trip_id) -> is_sorted_by_trip_id = True | integrity = True
  First 2: [0] Trip{id=1000379134, ts=80754, city= 1, fare=2914.46}
           [1] Trip{id=1000626651, ts= 5110, city=29, fare=3794.36}
  Last 2:  [9998] Trip{id=9997510192, ts=51050, city=40, fare=1008.47}
           [9999] Trip{id=9998470863, ts=71083, city= 2, fare=4571.28}
```

---

## 9. Team Contribution

*(Update task ownership below if your group divided sections differently before final submission.)*

| Member | Roll Number | Assigned Tasks |
|---|---|---|
| Haroon Waqar | `2023231` | Dataset generator (`seed = 2023231`), `Trip` integrity/stability suite, R1/R4 experiments, report & plots |
| Abdur Rehman | `2023054` | Counting Sort & LSD Radix Sort implementation, R2 stability analysis, What-If Cases 1 & 2 |
| Mustafa Avais | `2023564` | Bucket Sort (`Vec` & `Flat`) & Assignment 1 algorithm adaptation, extra-memory analysis, R3 experiments, What-If Cases 3 & 4 |

---

## 10. References

1. T. H. Cormen, C. E. Leiserson, R. L. Rivest, and C. Stein, *Introduction to Algorithms* (3rd/4th ed.), Chapter 8: Sorting in Linear Time (Sections 8.1–8.4).
2. Assignment 1 Code & Benchmark Results, `sorting-algorithms-analysis/`.
3. C++17 Standard Library Documentation (`<chrono>`, `<random>`, `<vector>`, `<unordered_set>`, `<filesystem>`), cppreference.com.
4. Matplotlib Documentation (`pyplot` log-log plotting), matplotlib.org.

