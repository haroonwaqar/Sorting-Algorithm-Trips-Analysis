
### R1: Trip Log (timestamp) — Average Time (ms)

| Records (n) | Insertion | Counting | Radix | Merge | Heap | Quick |
|---|---|---|---|---|---|---|
| 10000 | 0.0176 | 0.0498 | 0.0733 | 0.1334 | 0.4780 | 32.0064 |
| 100000 | 0.1604 | 0.2398 | 0.7682 | 1.4322 | 4.8091 | 3325.2356 |
| 1000000 | 1.6390 | 3.6434 | 10.9163 | 17.6514 | 54.4432 | DNF |

#### R1 Extra Memory Used (MiB beyond input array)

| Records (n) | Insertion | Counting | Radix | Merge | Heap | Quick |
|---|---|---|---|---|---|---|
| 10000 | 0.0000 MiB | 0.5585 MiB | 0.2299 MiB | 0.1153 MiB | 0.0000 MiB | 0.0008 MiB |
| 100000 | 0.0000 MiB | 2.6184 MiB | 2.2898 MiB | 1.1454 MiB | 0.0000 MiB | 0.0010 MiB |
| 1000000 | 0.0000 MiB | 23.2178 MiB | 22.8892 MiB | 11.4453 MiB | 0.0000 MiB | 0.0012 MiB |

### R2: City Report (city_code, stable) — Average Time (ms)

| Records (n) | Counting | Radix | Merge | Insertion |
|---|---|---|---|---|
| 10000 | 0.0151 | 0.0184 | 0.3639 | 14.9393 |
| 100000 | 0.1553 | 0.2047 | 4.5443 | 1555.9602 |
| 1000000 | 1.9790 | 2.4825 | 50.7794 | 156883.4679 |

#### R2 Extra Memory Used (MiB beyond input array)

| Records (n) | Counting | Radix | Merge | Insertion |
|---|---|---|---|---|
| 10000 | 0.2291 MiB | 0.2299 MiB | 0.1153 MiB | 0.0000 MiB |
| 100000 | 2.2890 MiB | 2.2898 MiB | 1.1454 MiB | 0.0000 MiB |
| 1000000 | 22.8884 MiB | 22.8892 MiB | 11.4453 MiB | 0.0000 MiB |

### R3: Pricing Report (fare) — Average Time (ms)

| Records (n) | Counting | Radix | Bucket (Flat) | Bucket (Vec) | Quick | Merge | Heap |
|---|---|---|---|---|---|---|---|
| 10000 | 0.1450 | 0.0520 | 0.0563 | 0.3814 | 0.4575 | 0.5854 | 0.6720 |
| 100000 | 0.3935 | 0.5337 | 0.6837 | 4.8111 | 6.1912 | 8.3047 | 9.7806 |
| 1000000 | 5.2752 | 7.3967 | 9.3126 | 96.6262 | 72.1388 | 95.8914 | 135.3823 |

#### R3 Extra Memory Used (MiB beyond input array)

| Records (n) | Counting | Radix | Bucket (Flat) | Bucket (Vec) | Quick | Merge | Heap |
|---|---|---|---|---|---|---|---|
| 10000 | 2.0790 MiB | 0.2299 MiB | 0.3052 MiB | 0.4738 MiB | 0.0008 MiB | 0.1153 MiB | 0.0000 MiB |
| 100000 | 4.1390 MiB | 2.2898 MiB | 3.0518 MiB | 4.7416 MiB | 0.0010 MiB | 1.1454 MiB | 0.0000 MiB |
| 1000000 | 24.7383 MiB | 22.8892 MiB | 30.5176 MiB | 49.4989 MiB | 0.0012 MiB | 11.4453 MiB | 0.0000 MiB |

### R4: Audit Report (trip_id) — Average Time (ms)

| Records (n) | Radix | Bucket (Flat) | Bucket (Vec) | Quick | Merge | Heap |
|---|---|---|---|---|---|---|
| 10000 | 0.0993 | 0.0574 | 0.3570 | 0.3804 | 0.4865 | 0.5705 |
| 100000 | 0.9725 | 0.7699 | 4.2972 | 5.1247 | 6.4918 | 8.6200 |
| 1000000 | 12.8798 | 9.6343 | 93.4974 | 62.8178 | 80.9320 | 117.0522 |

#### R4 Extra Memory Used (MiB beyond input array)

| Records (n) | Radix | Bucket (Flat) | Bucket (Vec) | Quick | Merge | Heap |
|---|---|---|---|---|---|---|
| 10000 | 0.2299 MiB | 0.3052 MiB | 0.4735 MiB | 0.0008 MiB | 0.1153 MiB | 0.0000 MiB |
| 100000 | 2.2898 MiB | 3.0518 MiB | 4.7411 MiB | 0.0010 MiB | 1.1454 MiB | 0.0000 MiB |
| 1000000 | 22.8892 MiB | 30.5176 MiB | 47.4070 MiB | 0.0012 MiB | 11.4453 MiB | 0.0000 MiB |
