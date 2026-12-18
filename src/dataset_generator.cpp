#include "dataset_generator.h"

#include <algorithm>
#include <random>
#include <unordered_set>

std::vector<Trip> generate_trips_custom(int n, uint32_t seed, int max_city_code, int max_late_shift) {
    std::vector<Trip> trips(n);
    if (n <= 0) return trips;

    std::mt19937_64 rng(seed);

    std::uniform_int_distribution<int64_t> id_dist(1000000000LL, 9999999999LL);
    std::uniform_int_distribution<int> ts_dist(0, 86399);
    std::uniform_int_distribution<int> city_dist(1, max_city_code);
    // 150.00 to 5000.00 in 0.01 PKR steps -> [15000, 500000] paisas
    std::uniform_int_distribution<int> fare_paisas_dist(15000, 500000);

    // 1) Generate non-decreasing timestamps covering [0, 86399] using O(n + 86400)
    //    counting buckets so we do not rely on std::sort.
    std::vector<int> ts_counts(86400, 0);
    for (int i = 0; i < n; ++i) {
        ts_counts[ts_dist(rng)]++;
    }
    int write_idx = 0;
    for (int sec = 0; sec < 86400; ++sec) {
        for (int c = 0; c < ts_counts[sec]; ++c) {
            trips[write_idx++].timestamp = sec;
        }
    }

    // 2) Assign unique 10-digit trip_id, city_code, and fare to each record.
    std::unordered_set<int64_t> seen_ids;
    seen_ids.reserve(static_cast<size_t>(n) * 2);
    for (int i = 0; i < n; ++i) {
        int64_t id = id_dist(rng);
        while (!seen_ids.insert(id).second) {
            id = id_dist(rng);
        }
        trips[i].trip_id = id;
        trips[i].city_code = city_dist(rng);
        trips[i].fare = fare_paisas_dist(rng) / 100.0;
    }

    // 3) Perturb ~1% of records by moving each chosen record up to max_late_shift positions
    //    (moving the entire Trip struct preserves all 4 fields together).
    int num_moves = std::max(1, n / 100);
    std::uniform_int_distribution<int> index_dist(0, n - 1);
    std::uniform_int_distribution<int> step_dist(1, max_late_shift);
    std::uniform_int_distribution<int> dir_dist(0, 1);

    for (int m = 0; m < num_moves; ++m) {
        int from = index_dist(rng);
        int dist = step_dist(rng);
        int to = (dir_dist(rng) == 0) ? (from - dist) : (from + dist);
        if (to < 0) to = 0;
        if (to >= n) to = n - 1;
        if (from == to) continue;

        Trip moved = trips[from];
        if (from < to) {
            for (int k = from; k < to; ++k) {
                trips[k] = trips[k + 1];
            }
        } else {
            for (int k = from; k > to; --k) {
                trips[k] = trips[k - 1];
            }
        }
        trips[to] = moved;
    }

    return trips;
}

std::vector<Trip> generate_trips(int n, uint32_t seed) {
    return generate_trips_custom(n, seed, 50, 100);
}
