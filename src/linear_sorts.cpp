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
void counting_sort(std::vector<Trip>& A, ReportKey key, Clock::time_point deadline) {
    if (A.size() <= 1) return;

    int min_key = 0, max_key = 0;
    counting_key_bounds(key, min_key, max_key);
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
// 3. Bucket Sort (for uniform fare in [150.00, 5000.00])
//    Expected O(n) time, O(n) extra space, STABLE.
// ==========================================================
static void insertion_sort_bucket(std::vector<Trip>& bucket) {
    int m = static_cast<int>(bucket.size());
    for (int i = 1; i < m; ++i) {
        Trip current = bucket[i];
        int j = i - 1;
        while (j >= 0 && current.fare < bucket[j].fare) {
            bucket[j + 1] = bucket[j];
            --j;
        }
        bucket[j + 1] = current;
    }
}

void bucket_sort_fare(std::vector<Trip>& A, Clock::time_point deadline) {
    const size_t n = A.size();
    if (n <= 1) return;

    constexpr double MIN_FARE = 150.0;
    constexpr double MAX_FARE = 5000.0;
    constexpr double SPAN = MAX_FARE - MIN_FARE;

    // CLRS Section 8.4 uses n buckets so expected bucket size is 1.
    const size_t num_buckets = n;
    std::vector<std::vector<Trip>> buckets(num_buckets);

    for (size_t i = 0; i < n; ++i) {
        check_deadline_linear(i, 65535, deadline);
        double norm = (A[i].fare - MIN_FARE) / SPAN;
        if (norm < 0.0) norm = 0.0;
        if (norm > 1.0) norm = 1.0;
        size_t b = static_cast<size_t>(norm * static_cast<double>(num_buckets - 1));
        buckets[b].push_back(A[i]);
    }

    size_t write_idx = 0;
    for (size_t b = 0; b < num_buckets; ++b) {
        if (buckets[b].empty()) continue;
        if (buckets[b].size() > 1) {
            insertion_sort_bucket(buckets[b]);
        }
        for (const Trip& t : buckets[b]) {
            A[write_idx++] = t;
        }
    }
}

// ==========================================================
// Extra memory estimates / measurement (bytes beyond input vector A)
// ==========================================================
size_t counting_sort_extra_bytes(size_t n, ReportKey key) {
    int min_key = 0, max_key = 0;
    counting_key_bounds(key, min_key, max_key);
    size_t range = static_cast<size_t>(max_key - min_key + 1);
    return n * sizeof(Trip) + range * sizeof(int);
}

size_t radix_sort_extra_bytes(size_t n) {
    return n * sizeof(Trip) + 256 * sizeof(int);
}

size_t measure_bucket_sort_extra_bytes(const std::vector<Trip>& sample) {
    const size_t n = sample.size();
    if (n == 0) return 0;

    constexpr double MIN_FARE = 150.0;
    constexpr double MAX_FARE = 5000.0;
    constexpr double SPAN = MAX_FARE - MIN_FARE;

    std::vector<std::vector<Trip>> buckets(n);
    for (size_t i = 0; i < n; ++i) {
        double norm = (sample[i].fare - MIN_FARE) / SPAN;
        if (norm < 0.0) norm = 0.0;
        if (norm > 1.0) norm = 1.0;
        size_t b = static_cast<size_t>(norm * static_cast<double>(n - 1));
        buckets[b].push_back(sample[i]);
    }

    size_t total_bytes = buckets.capacity() * sizeof(std::vector<Trip>);
    for (const auto& b : buckets) {
        total_bytes += b.capacity() * sizeof(Trip);
    }
    return total_bytes;
}
