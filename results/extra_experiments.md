## A4. What-If Case 1 Experiment (`city_code` in `1..1,000,000`, `n = 1,000,000`, input = R1)

| Algorithm | Avg Time (ms) | Extra Memory (MiB) | Stable? | Verified |
|---|---:|---:|---|---|
| Counting Sort (k = 1,000,000) | 5.4984 | 26.7029 MiB | Yes | True |
| LSD Radix Sort (3-pass base 256) | 7.5634 | 22.8892 MiB | Yes | True |

## A5. Total Time at `n = 1,000,000` for `R1 + R2 + R3 + R4`

| Strategy | R1 (ms) | R2 (ms) | R3 (ms) | R4 (ms) | Total (ms) |
|---|---:|---:|---:|---:|---:|
| Tailored Pipeline (Insertion / Counting / Counting / Bucket (Flat)) | 1.6390 | 1.9790 | 5.2752 | 9.6343 | 18.5275 |
| Single Algorithm: LSD Radix Sort | 10.9163 | 2.4825 | 7.3967 | 12.8798 | 33.6753 |
| Single Algorithm: Merge Sort | 17.6514 | 50.7794 | 95.8914 | 80.9320 | 245.2541 |

## A6. R1 Robustness Stress Test (1% late records up to 1,000 positions, `n = 1,000,000`)

| Algorithm | Avg Time (ms) | Extra Memory (MiB) | Stable? | Verified |
|---|---:|---:|---|---|
| Insertion Sort | 4.4045 | 0.0000 MiB | Yes | True |
| Counting Sort (k = 86,400) | 3.8332 | 23.2178 MiB | Yes | True |
