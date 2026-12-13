#ifndef COMPARISON_SORTS_H
#define COMPARISON_SORTS_H

#include <cstddef>
#include <vector>

#include "trip.h"

// Identifies which field of Trip is used as the sorting key.
enum class ReportKey {
    TIMESTAMP,  // R1: Trip log (0 .. 86399)
    CITY_CODE,  // R2: City report (1 .. 50, stability required)
    FARE,       // R3: Pricing report (150.00 .. 5000.00)
    TRIP_ID     // R4: Audit report (10-digit unique ID)
};

// Uniform key comparison used by all comparison-based algorithms.
inline bool trip_less(const Trip& a, const Trip& b, ReportKey key) {
    switch (key) {
        case ReportKey::TIMESTAMP: return a.timestamp < b.timestamp;
        case ReportKey::CITY_CODE: return a.city_code < b.city_code;
        case ReportKey::FARE:      return a.fare < b.fare;
        case ReportKey::TRIP_ID:   return a.trip_id < b.trip_id;
    }
    return false;
}

// Reused from Assignment 1 and adapted for Trip records:
// `deadline` enforces the 5-minute DNF timeout; pass Clock::time_point::max() for no limit.
void insertion_sort(std::vector<Trip>& A, ReportKey key, Clock::time_point deadline);
void merge_sort(std::vector<Trip>& A, ReportKey key, Clock::time_point deadline);
void quick_sort(std::vector<Trip>& A, ReportKey key, Clock::time_point deadline);
void heap_sort(std::vector<Trip>& A, ReportKey key, Clock::time_point deadline);

// Estimates peak auxiliary memory (in bytes) beyond the input vector A itself.
size_t insertion_sort_extra_bytes(size_t n);
size_t merge_sort_extra_bytes(size_t n);
size_t quick_sort_extra_bytes(size_t n, bool worst_case);
size_t heap_sort_extra_bytes(size_t n);

#endif
