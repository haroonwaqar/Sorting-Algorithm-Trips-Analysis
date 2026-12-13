#ifndef LINEAR_SORTS_H
#define LINEAR_SORTS_H

#include <cstddef>
#include <vector>

#include "comparison_sorts.h"
#include "trip.h"

// Non-comparison sorting algorithms (CLRS Chapter 8) for Trip records.
// All three preserve record integrity (moving complete Trip structs) and are STABLE.

// Stable Counting Sort for bounded integer keys (TIMESTAMP: 0..86399, CITY_CODE: 1..50).
void counting_sort(std::vector<Trip>& A, ReportKey key, Clock::time_point deadline);

// Stable LSD Radix Sort (base 256, 1 byte per pass) for non-negative integer keys
// (TIMESTAMP, CITY_CODE, FARE scaled to paisas, and 10-digit TRIP_ID).
void radix_sort(std::vector<Trip>& A, ReportKey key, Clock::time_point deadline);

// Stable Bucket Sort for uniformly distributed fare in [150.00, 5000.00],
// using Insertion Sort inside each bucket (CLRS Section 8.4).
void bucket_sort_fare(std::vector<Trip>& A, Clock::time_point deadline);

// Extra memory (bytes beyond the input vector A).
size_t counting_sort_extra_bytes(size_t n, ReportKey key);
size_t radix_sort_extra_bytes(size_t n);
size_t measure_bucket_sort_extra_bytes(const std::vector<Trip>& sample);

#endif
