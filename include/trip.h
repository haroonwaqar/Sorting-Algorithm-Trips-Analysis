#ifndef TRIP_H
#define TRIP_H

#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

// Reused from Assignment 1: steady clock and timeout signal for the 5-minute limit.
using Clock = std::chrono::steady_clock;
struct TimeoutError {};

// Represents one daily ride-hailing trip record.
// Note: trip_id uses int64_t because 10-digit IDs (up to 9,999,999,999)
// exceed the 32-bit signed int limit (~2.14 billion).
struct Trip {
    int64_t trip_id;
    int timestamp;
    int city_code;
    double fare;
};

// Converts fare (in PKR, 2 decimal places) to integer paisas for exact
// comparison, bucketing, or radix-based sorting without floating-point drift.
inline int fare_to_paisas(const Trip& t) {
    return static_cast<int>(std::llround(t.fare * 100.0));
}

// ==========================================================
// Verification helpers (sortedness, stability, integrity)
// ==========================================================
inline bool is_sorted_by_timestamp(const std::vector<Trip>& A) {
    for (size_t i = 0; i + 1 < A.size(); ++i) {
        if (A[i].timestamp > A[i + 1].timestamp) return false;
    }
    return true;
}

// For R2 (City report): sorted by city_code, AND within each city,
// trips must remain in non-decreasing timestamp order (stability check).
inline bool is_sorted_by_city_then_timestamp(const std::vector<Trip>& A) {
    for (size_t i = 0; i + 1 < A.size(); ++i) {
        if (A[i].city_code > A[i + 1].city_code) return false;
        if (A[i].city_code == A[i + 1].city_code &&
            A[i].timestamp > A[i + 1].timestamp) {
            return false;
        }
    }
    return true;
}

inline bool is_sorted_by_fare(const std::vector<Trip>& A) {
    for (size_t i = 0; i + 1 < A.size(); ++i) {
        if (A[i].fare > A[i + 1].fare) return false;
    }
    return true;
}

inline bool is_sorted_by_trip_id(const std::vector<Trip>& A) {
    for (size_t i = 0; i + 1 < A.size(); ++i) {
        if (A[i].trip_id > A[i + 1].trip_id) return false;
    }
    return true;
}

// Computes an order-independent fingerprint over ALL four fields of every Trip.
// If any field is lost, duplicated, or mixed between records, the fingerprint changes.
namespace detail {
inline uint64_t splitmix64(uint64_t x) {
    x += 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

inline uint64_t hash_trip(const Trip& t) {
    uint64_t h = splitmix64(static_cast<uint64_t>(t.trip_id));
    h ^= splitmix64(static_cast<uint64_t>(t.timestamp) + 0x100000001ULL);
    h ^= splitmix64(static_cast<uint64_t>(t.city_code) + 0x200000002ULL);
    h ^= splitmix64(static_cast<uint64_t>(fare_to_paisas(t)) + 0x300000003ULL);
    return splitmix64(h);
}
}  // namespace detail

inline bool verify_record_integrity(const std::vector<Trip>& original,
                                    const std::vector<Trip>& sorted) {
    if (original.size() != sorted.size()) return false;
    uint64_t xor_orig = 0, xor_sort = 0;
    uint64_t sum_orig = 0, sum_sort = 0;
    for (size_t i = 0; i < original.size(); ++i) {
        uint64_t ho = detail::hash_trip(original[i]);
        uint64_t hs = detail::hash_trip(sorted[i]);
        xor_orig ^= ho;
        xor_sort ^= hs;
        sum_orig += ho;
        sum_sort += hs;
    }
    return xor_orig == xor_sort && sum_orig == sum_sort;
}

// ==========================================================
// Formatting helpers for sample output and screenshots
// ==========================================================
inline std::string format_trip(const Trip& t) {
    std::ostringstream oss;
    oss << "Trip{id=" << t.trip_id
        << ", ts=" << std::setw(5) << t.timestamp
        << ", city=" << std::setw(2) << t.city_code
        << ", fare=" << std::fixed << std::setprecision(2) << std::setw(7) << t.fare << "}";
    return oss.str();
}

inline void print_head_tail(const std::string& title, const std::vector<Trip>& A, size_t count = 10) {
    std::cout << title << " (n = " << A.size() << ")\n";
    size_t head = std::min(count, A.size());
    std::cout << "  First " << head << ":\n";
    for (size_t i = 0; i < head; ++i) {
        std::cout << "    [" << i << "] " << format_trip(A[i]) << "\n";
    }
    if (A.size() > count) {
        size_t start_tail = A.size() - std::min(count, A.size());
        std::cout << "  Last " << (A.size() - start_tail) << ":\n";
        for (size_t i = start_tail; i < A.size(); ++i) {
            std::cout << "    [" << i << "] " << format_trip(A[i]) << "\n";
        }
    }
}

#endif
