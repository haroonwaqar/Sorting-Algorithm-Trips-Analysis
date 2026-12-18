#ifndef LINEAR_SORTS_H
#define LINEAR_SORTS_H

#include <cstddef>
#include <vector>

#include "comparison_sorts.h"
#include "trip.h"

// Non-comparison sorting algorithms (CLRS Chapter 8) for Trip records.
// All implementations preserve record integrity (moving complete Trip structs) and are STABLE.

// Stable Counting Sort for bounded integer keys:
//   TIMESTAMP (0..86399), CITY_CODE (1..50), FARE in paisas (15000..500000).
void counting_sort(std::vector<Trip>& A, ReportKey key, Clock::time_point deadline);

// Parameterized Counting Sort for custom bounds (used in What-If Case 1: city_code 1..1,000,000).
void counting_sort_range(std::vector<Trip>& A, ReportKey key,
                         int min_key, int max_key, Clock::time_point deadline);

// Stable LSD Radix Sort (base 256, 1 byte per pass) for non-negative integer keys
// (TIMESTAMP, CITY_CODE, FARE scaled to paisas, and 10-digit TRIP_ID).
void radix_sort(std::vector<Trip>& A, ReportKey key, Clock::time_point deadline);

// Stable Bucket Sort (CLRS Section 8.4) using vector<vector<Trip>> with n buckets
// and Insertion Sort inside each bucket. Supports FARE and TRIP_ID.
void bucket_sort_vec(std::vector<Trip>& A, ReportKey key, Clock::time_point deadline);

// Optimized flat-array Bucket Sort: counts elements per bucket, computes prefix sums,
// scatters into one contiguous output array, and runs Insertion Sort within each bucket.
// Supports FARE and TRIP_ID.
void bucket_sort_flat(std::vector<Trip>& A, ReportKey key, Clock::time_point deadline);

// Extra memory (bytes beyond the input vector A).
size_t counting_sort_extra_bytes(size_t n, ReportKey key);
size_t counting_sort_range_extra_bytes(size_t n, int min_key, int max_key);
size_t radix_sort_extra_bytes(size_t n);
size_t measure_bucket_vec_extra_bytes(const std::vector<Trip>& sample, ReportKey key);
size_t bucket_flat_extra_bytes(size_t n);

#endif
