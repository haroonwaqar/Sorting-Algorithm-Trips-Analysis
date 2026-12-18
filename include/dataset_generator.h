#ifndef DATASET_GENERATOR_H
#define DATASET_GENERATOR_H

#include <cstdint>
#include <vector>

#include "trip.h"

// Default random seed: group member roll number 2023231 (without 'u').
constexpr uint32_t DEFAULT_SEED = 2023231U;

// Generates n synthetic Trip records following all Assignment 2 rules:
// - trip_id:   unique random 10-digit integers [1000000000, 9999999999]
// - timestamp: integers in [0, 86399] initially non-decreasing, then ~1% of
//              records are shifted by a short distance (at most 100 positions)
// - city_code: uniform random integers in [1, 50]
// - fare:      uniform random numbers in [150.00, 5000.00], 2 decimal places
std::vector<Trip> generate_trips(int n, uint32_t seed = DEFAULT_SEED);

// Custom variant used ONLY for What-If Case 1 (max_city_code = 1000000) and
// R1 robustness stress testing (max_late_shift = 1000). Keeps main dataset rules untouched.
std::vector<Trip> generate_trips_custom(int n, uint32_t seed, int max_city_code, int max_late_shift);

#endif
