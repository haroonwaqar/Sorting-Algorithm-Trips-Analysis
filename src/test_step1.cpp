#include <cassert>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <unordered_set>
#include <vector>

#include "dataset_generator.h"
#include "trip.h"

static bool trips_equal(const Trip& a, const Trip& b) {
    return a.trip_id == b.trip_id &&
           a.timestamp == b.timestamp &&
           a.city_code == b.city_code &&
           fare_to_paisas(a) == fare_to_paisas(b);
}

static void validate_dataset(int n, uint32_t seed, bool print_samples) {
    auto t0 = Clock::now();
    std::vector<Trip> trips = generate_trips(n, seed);
    auto t1 = Clock::now();
    double gen_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();

    assert(static_cast<int>(trips.size()) == n);

    std::unordered_set<int64_t> ids;
    ids.reserve(static_cast<size_t>(n) * 2);

    int min_ts = 86399, max_ts = 0;
    int min_city = 50, max_city = 1;
    double min_fare = 5000.0, max_fare = 150.0;
    int adjacent_drops = 0;

    for (int i = 0; i < n; ++i) {
        const Trip& t = trips[i];
        assert(t.trip_id >= 1000000000LL && t.trip_id <= 9999999999LL);
        assert(ids.insert(t.trip_id).second && "Duplicate trip_id found!");
        assert(t.timestamp >= 0 && t.timestamp <= 86399);
        assert(t.city_code >= 1 && t.city_code <= 50);
        assert(t.fare >= 150.00 && t.fare <= 5000.00);

        if (t.timestamp < min_ts) min_ts = t.timestamp;
        if (t.timestamp > max_ts) max_ts = t.timestamp;
        if (t.city_code < min_city) min_city = t.city_code;
        if (t.city_code > max_city) max_city = t.city_code;
        if (t.fare < min_fare) min_fare = t.fare;
        if (t.fare > max_fare) max_fare = t.fare;

        if (i > 0 && trips[i - 1].timestamp > t.timestamp) {
            adjacent_drops++;
        }
    }

    std::cout << "n = " << std::setw(7) << n
              << " | gen = " << std::fixed << std::setprecision(1) << std::setw(6) << gen_ms << " ms"
              << " | unique_ids = OK"
              << " | ts=[" << min_ts << "," << max_ts << "]"
              << " | adj_drops=" << adjacent_drops
              << " | city=[" << min_city << "," << max_city << "]"
              << " | fare=[" << std::setprecision(2) << min_fare << "," << max_fare << "]\n";

    if (print_samples) {
        std::cout << "\n";
        print_head_tail("Sample generated records", trips, 5);
        std::cout << "\n";
    }
}

int main() {
    std::cout << "Step 1 Verification (seed = " << DEFAULT_SEED << ")\n";
    std::cout << "-------------------------------------------------------------------\n";

    // Reproducibility check
    auto a = generate_trips(10000, DEFAULT_SEED);
    auto b = generate_trips(10000, DEFAULT_SEED);
    assert(a.size() == b.size());
    for (size_t i = 0; i < a.size(); ++i) {
        assert(trips_equal(a[i], b[i]));
    }
    std::cout << "Reproducibility check (seed " << DEFAULT_SEED << "): PASSED\n\n";

    validate_dataset(10000, DEFAULT_SEED, true);
    validate_dataset(100000, DEFAULT_SEED, false);
    validate_dataset(1000000, DEFAULT_SEED, false);

    std::cout << "\nAll Step 1 dataset checks PASSED.\n";
    return 0;
}
