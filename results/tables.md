
### R1: Trip Log (timestamp) — Average Time (ms)

| Records (n) | Insertion | Counting | Radix | Merge | Heap | Quick |
|---|---|---|---|---|---|---|
| 10000 | 0.0193 | 0.0527 | 0.1266 | 0.2581 | 0.5657 | 32.2008 |
| 100000 | 0.1642 | 0.2462 | 0.7880 | 1.4932 | 4.4083 | 3320.9379 |
| 1000000 | 1.6623 | 3.6408 | 11.0034 | 17.7301 | 52.3154 | DNF |

#### R1 Extra Memory Used (MB beyond input array)

| Records (n) | Insertion | Counting | Radix | Merge | Heap | Quick |
|---|---|---|---|---|---|---|
| 10000 | 0.0000 MB | 0.5585 MB | 0.2299 MB | 0.1153 MB | 0.0000 MB | 0.0008 MB |
| 100000 | 0.0000 MB | 2.6184 MB | 2.2898 MB | 1.1454 MB | 0.0000 MB | 0.0010 MB |
| 1000000 | 0.0000 MB | 23.2178 MB | 22.8892 MB | 11.4453 MB | 0.0000 MB | 0.0012 MB |

### R2: City Report (city_code, stable) — Average Time (ms)

| Records (n) | Counting | Radix | Merge | Insertion |
|---|---|---|---|---|
| 10000 | 0.0176 | 0.0186 | 0.3838 | 15.0812 |
| 100000 | 0.1493 | 0.2013 | 4.5913 | 1675.0741 |
| 1000000 | 2.1684 | 2.6154 | 51.5164 | 157860.3422 |

#### R2 Extra Memory Used (MB beyond input array)

| Records (n) | Counting | Radix | Merge | Insertion |
|---|---|---|---|---|
| 10000 | 0.2291 MB | 0.2299 MB | 0.1153 MB | 0.0000 MB |
| 100000 | 2.2890 MB | 2.2898 MB | 1.1454 MB | 0.0000 MB |
| 1000000 | 22.8884 MB | 22.8892 MB | 11.4453 MB | 0.0000 MB |

### R3: Pricing Report (fare) — Average Time (ms)

| Records (n) | Bucket | Radix | Quick | Merge | Heap |
|---|---|---|---|---|---|
| 10000 | 0.3858 | 0.0542 | 0.4485 | 0.5860 | 0.6619 |
| 100000 | 4.5512 | 0.5371 | 6.2225 | 8.0790 | 9.7917 |
| 1000000 | 101.9325 | 7.4084 | 74.1984 | 99.6173 | 133.0176 |

#### R3 Extra Memory Used (MB beyond input array)

| Records (n) | Bucket | Radix | Quick | Merge | Heap |
|---|---|---|---|---|---|
| 10000 | 0.4737 MB | 0.2299 MB | 0.0008 MB | 0.1153 MB | 0.0000 MB |
| 100000 | 4.7431 MB | 2.2898 MB | 0.0010 MB | 1.1454 MB | 0.0000 MB |
| 1000000 | 49.4989 MB | 22.8892 MB | 0.0012 MB | 11.4453 MB | 0.0000 MB |

### R4: Audit Report (trip_id) — Average Time (ms)

| Records (n) | Radix | Quick | Merge | Heap |
|---|---|---|---|---|
| 10000 | 0.0945 | 0.3801 | 0.4841 | 0.5474 |
| 100000 | 1.0114 | 5.1702 | 6.7865 | 8.3092 |
| 1000000 | 12.7192 | 63.7365 | 82.2913 | 123.1397 |

#### R4 Extra Memory Used (MB beyond input array)

| Records (n) | Radix | Quick | Merge | Heap |
|---|---|---|---|---|
| 10000 | 0.2299 MB | 0.0008 MB | 0.1153 MB | 0.0000 MB |
| 100000 | 2.2898 MB | 0.0010 MB | 1.1454 MB | 0.0000 MB |
| 1000000 | 22.8892 MB | 0.0012 MB | 11.4453 MB | 0.0000 MB |
