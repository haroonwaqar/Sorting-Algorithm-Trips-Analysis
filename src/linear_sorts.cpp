#include "linear_sorts.h"

#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <utility>

static inline void check_deadline_linear(size_t step, size_t mask, Clock::time_point deadline) {
    if ((step & mask) == 0 && Clock::now() > deadline) {
        throw TimeoutError();
    }
}

// Extracts a non-negative integer key for Counting Sort / Radix Sort.
static inline uint64_t extract_uint_key(const Trip& t, ReportKey key) {
    switch (key) {
        case ReportKey::TIMESTAMP: return static_cast<uint64_t>(t.timestamp);
        case ReportKey::CITY_CODE: return static_cast<uint64_t>(t.city_code);
        case ReportKey::FARE:      return static_cast<uint64_t>(fare_to_paisas(t));
        case ReportKey::TRIP_ID:   return static_cast<uint64_t>(t.trip_id);
    }
    return 0;
}

static void counting_key_bounds(ReportKey key, int& min_key, int& max_key) {
    switch (key) {
        case ReportKey::TIMESTAMP:
            min_key = 0;
            max_key = 86399;
            return;
        case ReportKey::CITY_CODE:
            min_key = 1;
            max_key = 50;
            return;
        case ReportKey::FARE:
            min_key = 15000;
            max_key = 500000;
            return;
        case ReportKey::TRIP_ID:
            throw std::invalid_argument("Counting Sort is infeasible for 10-digit trip_id range.");
    }
}

// ==========================================================
// 1. Counting Sort — O(n + k) time, O(n + k) extra space, STABLE.
// ==========================================================
void counting_sort_range(std::vector<Trip>& A, ReportKey key,
                         int min_key, int max_key, Clock::time_point deadline) {
    if (A.size() <= 1) return;

    int range = max_key - min_key + 1;
    std::vector<int> count(range, 0);
    for (size_t i = 0; i < A.size(); ++i) {
        int k = static_cast<int>(extract_uint_key(A[i], key)) - min_key;
        count[k]++;
    }

    // Prefix sums give the ending position (1-based) of each key value.
    for (int i = 1; i < range; ++i) {
        count[i] += count[i - 1];
    }

    // Traverse RIGHT-TO-LEFT so equal keys keep their original relative order (stable).
    std::vector<Trip> output(A.size());
    for (size_t idx = A.size(); idx-- > 0;) {
        check_deadline_linear(idx, 65535, deadline);
        int k = static_cast<int>(extract_uint_key(A[idx], key)) - min_key;
        int pos = --count[k];
        output[pos] = A[idx];
    }

    A.swap(output);
}

void counting_sort(std::vector<Trip>& A, ReportKey key, Clock::time_point deadline) {
    int min_key = 0, max_key = 0;
    counting_key_bounds(key, min_key, max_key);
    counting_sort_range(A, key, min_key, max_key, deadline);
}

// ==========================================================
// 2. LSD Radix Sort (base 256) — O(d * (n + 256)) time, O(n) extra space, STABLE.
//    Each pass sorts by one 8-bit digit (byte) using Counting Sort.
// ==========================================================
void radix_sort(std::vector<Trip>& A, ReportKey key, Clock::time_point deadline) {
    const size_t n = A.size();
    if (n <= 1) return;

    uint64_t max_val = 0;
    for (size_t i = 0; i < n; ++i) {
        uint64_t v = extract_uint_key(A[i], key);
        if (v > max_val) max_val = v;
    }

    constexpr int BASE = 256;
    constexpr uint64_t MASK = BASE - 1;

    std::vector<Trip> output(n);
    int count[BASE];

    for (unsigned shift = 0; (max_val >> shift) > 0; shift += 8) {
        check_deadline_linear(shift, 0, deadline);
        for (int b = 0; b < BASE; ++b) count[b] = 0;

        for (size_t i = 0; i < n; ++i) {
            int digit = static_cast<int>((extract_uint_key(A[i], key) >> shift) & MASK);
            count[digit]++;
        }

        for (int b = 1; b < BASE; ++b) {
            count[b] += count[b - 1];
        }

        // Backward placement preserves stability across passes.
        for (size_t idx = n; idx-- > 0;) {
            int digit = static_cast<int>((extract_uint_key(A[idx], key) >> shift) & MASK);
            output[--count[digit]] = A[idx];
        }

        A.swap(output);
    }
}

// ==========================================================
// 3. Bucket Sort helpers shared by vector-of-vectors and flat-array variants
// ==========================================================
static inline size_t bucket_index_for(const Trip& t, ReportKey key, size_t num_buckets) {
    double norm = 0.0;
    if (key == ReportKey::FARE) {
        constexpr double MIN_FARE = 150.0;
        constexpr double SPAN = 5000.0 - 150.0 + 1e-9;
        norm = (t.fare - MIN_FARE) / SPAN;
    } else if (key == ReportKey::TRIP_ID) {
        constexpr int64_t MIN_ID = 1000000000LL;
        constexpr double SPAN = static_cast<double>(9999999999LL - 1000000000LL) + 1.0;
        norm = static_cast<double>(t.trip_id - MIN_ID) / SPAN;
    } else {
        throw std::invalid_argument("Bucket Sort is only configured for FARE and TRIP_ID.");
    }

    if (norm < 0.0) norm = 0.0;
    size_t idx = static_cast<size_t>(norm * static_cast<double>(num_buckets));
    if (idx >= num_buckets) idx = num_buckets - 1;
    return idx;
}

static inline void insertion_sort_range(std::vector<Trip>& A, int lo, int hi, ReportKey key) {
    for (int i = lo + 1; i < hi; ++i) {
        Trip current = A[i];
        int j = i - 1;
        while (j >= lo && trip_less(current, A[j], key)) {
            A[j + 1] = A[j];
            --j;
        }
        A[j + 1] = current;
    }
}

// (3a) Textbook CLRS Bucket Sort using vector<vector<Trip>> with n buckets.
void bucket_sort_vec(std::vector<Trip>& A, ReportKey key, Clock::time_point deadline) {
    const size_t n = A.size();
    if (n <= 1) return;

    std::vector<std::vector<Trip>> buckets(n);
    for (size_t i = 0; i < n; ++i) {
        check_deadline_linear(i, 65535, deadline);
        buckets[bucket_index_for(A[i], key, n)].push_back(A[i]);
    }

    size_t write_idx = 0;
    for (size_t b = 0; b < n; ++b) {
        if (buckets[b].empty()) continue;
        if (buckets[b].size() > 1) {
            insertion_sort_range(buckets[b], 0, static_cast<int>(buckets[b].size()), key);
        }
        for (const Trip& t : buckets[b]) {
            A[write_idx++] = t;
        }
    }
}

// (3b) Optimized Flat-Array Bucket Sort:
//      1) Count records per bucket.
//      2) Prefix sums -> bucket start offsets.
//      3) Scatter into one contiguous output array (stable forward pass).
//      4) Insertion Sort within each contiguous bucket slice [bounds[b], bounds[b+1]).
void bucket_sort_flat(std::vector<Trip>& A, ReportKey key, Clock::time_point deadline) {
    const size_t n = A.size();
    if (n <= 1) return;

    std::vector<int> bounds(n + 1, 0);
    for (size_t i = 0; i < n; ++i) {
        check_deadline_linear(i, 65535, deadline);
        size_t b = bucket_index_for(A[i], key, n);
        bounds[b + 1]++;
    }

    for (size_t b = 1; b <= n; ++b) {
        bounds[b] += bounds[b - 1];
    }

    std::vector<int> write_pos(bounds.begin(), bounds.begin() + static_cast<std::ptrdiff_t>(n));
    std::vector<Trip> output(n);
    for (size_t i = 0; i < n; ++i) {
        check_deadline_linear(i, 65535, deadline);
        size_t b = bucket_index_for(A[i], key, n);
        output[write_pos[b]++] = A[i];
    }

    for (size_t b = 0; b < n; ++b) {
        int lo = bounds[b];
        int hi = bounds[b + 1];
        if (hi - lo > 1) {
            insertion_sort_range(output, lo, hi, key);
        }
    }

    A.swap(output);
}

// ==========================================================
// Extra memory estimates / measurement (bytes beyond input vector A)
// ==========================================================
size_t counting_sort_range_extra_bytes(size_t n, int min_key, int max_key) {
    size_t range = static_cast<size_t>(max_key - min_key + 1);
    return n * sizeof(Trip) + range * sizeof(int);
}

size_t counting_sort_extra_bytes(size_t n, ReportKey key) {
    int min_key = 0, max_key = 0;
    counting_key_bounds(key, min_key, max_key);
    return counting_sort_range_extra_bytes(n, min_key, max_key);
}

size_t radix_sort_extra_bytes(size_t n) {
    return n * sizeof(Trip) + 256 * sizeof(int);
}

size_t measure_bucket_vec_extra_bytes(const std::vector<Trip>& sample, ReportKey key) {
    const size_t n = sample.size();
    if (n == 0) return 0;

    std::vector<std::vector<Trip>> buckets(n);
    for (size_t i = 0; i < n; ++i) {
        buckets[bucket_index_for(sample[i], key, n)].push_back(sample[i]);
    }

    size_t total_bytes = buckets.capacity() * sizeof(std::vector<Trip>);
    for (const auto& b : buckets) {
        total_bytes += b.capacity() * sizeof(Trip);
    }
    return total_bytes;
}

size_t bucket_flat_extra_bytes(size_t n) {
    return n * sizeof(Trip) + (2 * n + 1) * sizeof(int);
}
