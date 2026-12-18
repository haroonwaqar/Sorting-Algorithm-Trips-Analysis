#include <cassert>
#include <iostream>
#include <string>
#include <vector>

#include "comparison_sorts.h"
#include "dataset_generator.h"
#include "linear_sorts.h"
#include "trip.h"

static const Clock::time_point NO_LIMIT = Clock::time_point::max();

static void check_r1(const std::vector<Trip>& base, const std::string& name,
                     void (*fn)(std::vector<Trip>&, ReportKey, Clock::time_point)) {
    std::vector<Trip> copy = base;
    fn(copy, ReportKey::TIMESTAMP, NO_LIMIT);
    bool ok_sort = is_sorted_by_timestamp(copy);
    bool ok_int = verify_record_integrity(base, copy);
    std::cout << "  [R1] " << name << ": sorted=" << (ok_sort ? "PASS" : "FAIL")
              << ", integrity=" << (ok_int ? "PASS" : "FAIL") << "\n";
    assert(ok_sort && ok_int);
}

static void check_r2_stable(const std::vector<Trip>& r1_sorted, const std::string& name,
                            void (*fn)(std::vector<Trip>&, ReportKey, Clock::time_point),
                            bool expect_stable) {
    std::vector<Trip> copy = r1_sorted;
    fn(copy, ReportKey::CITY_CODE, NO_LIMIT);

    bool ok_city = true;
    for (size_t i = 0; i + 1 < copy.size(); ++i) {
        if (copy[i].city_code > copy[i + 1].city_code) {
            ok_city = false;
            break;
        }
    }
    bool ok_stable = is_sorted_by_city_then_timestamp(copy);
    bool ok_int = verify_record_integrity(r1_sorted, copy);

    std::cout << "  [R2] " << name << ": city_sorted=" << (ok_city ? "PASS" : "FAIL")
              << ", stable(ts_order)=" << (ok_stable ? "PASS" : "FAIL")
              << ", integrity=" << (ok_int ? "PASS" : "FAIL") << "\n";
    assert(ok_city && ok_int);
    if (expect_stable) {
        assert(ok_stable);
    }
}

static void check_r3(const std::vector<Trip>& base, const std::string& name,
                     void (*fn)(std::vector<Trip>&, ReportKey, Clock::time_point)) {
    std::vector<Trip> copy = base;
    fn(copy, ReportKey::FARE, NO_LIMIT);
    bool ok_sort = is_sorted_by_fare(copy);
    bool ok_int = verify_record_integrity(base, copy);
    std::cout << "  [R3] " << name << ": sorted=" << (ok_sort ? "PASS" : "FAIL")
              << ", integrity=" << (ok_int ? "PASS" : "FAIL") << "\n";
    assert(ok_sort && ok_int);
}

static void check_r4(const std::vector<Trip>& base, const std::string& name,
                     void (*fn)(std::vector<Trip>&, ReportKey, Clock::time_point)) {
    std::vector<Trip> copy = base;
    fn(copy, ReportKey::TRIP_ID, NO_LIMIT);
    bool ok_sort = is_sorted_by_trip_id(copy);
    bool ok_int = verify_record_integrity(base, copy);
    std::cout << "  [R4] " << name << ": sorted=" << (ok_sort ? "PASS" : "FAIL")
              << ", integrity=" << (ok_int ? "PASS" : "FAIL") << "\n";
    assert(ok_sort && ok_int);
}

int main() {
    for (int n : {1, 2, 15, 500, 10000}) {
        std::cout << "=== Correctness Suite (n = " << n << ", seed = " << DEFAULT_SEED << ") ===\n";
        std::vector<Trip> base = generate_trips(n, DEFAULT_SEED);

        // R1: Trip log (timestamp)
        check_r1(base, "Insertion", insertion_sort);
        check_r1(base, "Merge    ", merge_sort);
        check_r1(base, "Quick    ", quick_sort);
        check_r1(base, "Heap     ", heap_sort);
        check_r1(base, "Counting ", counting_sort);
        check_r1(base, "Radix    ", radix_sort);

        // Prepare R1 sorted input as required for R2
        std::vector<Trip> r1_sorted = base;
        insertion_sort(r1_sorted, ReportKey::TIMESTAMP, NO_LIMIT);

        // R2: City report (must preserve timestamp order inside each city)
        check_r2_stable(r1_sorted, "Counting ", counting_sort, true);
        check_r2_stable(r1_sorted, "Radix    ", radix_sort, true);
        check_r2_stable(r1_sorted, "Merge    ", merge_sort, true);
        check_r2_stable(r1_sorted, "Insertion", insertion_sort, true);
        // Unstable algorithms checked for integrity/primary key only (expected to break stability for n>=500)
        check_r2_stable(r1_sorted, "Quick(unstable)", quick_sort, false);
        check_r2_stable(r1_sorted, "Heap (unstable)", heap_sort, false);

        // R3: Pricing report (fare)
        check_r3(base, "BucketVec ", bucket_sort_vec);
        check_r3(base, "BucketFlat", bucket_sort_flat);
        check_r3(base, "Counting  ", counting_sort);
        check_r3(base, "Radix     ", radix_sort);
        check_r3(base, "Merge     ", merge_sort);
        check_r3(base, "Quick     ", quick_sort);
        check_r3(base, "Heap      ", heap_sort);
        check_r3(base, "Insertion ", insertion_sort);

        // R4: Audit report (trip_id)
        check_r4(base, "BucketVec ", bucket_sort_vec);
        check_r4(base, "BucketFlat", bucket_sort_flat);
        check_r4(base, "Radix     ", radix_sort);
        check_r4(base, "Merge     ", merge_sort);
        check_r4(base, "Quick     ", quick_sort);
        check_r4(base, "Heap      ", heap_sort);
        check_r4(base, "Insertion ", insertion_sort);
    }

    // What-If Case 1 stability test (city_code in 1..1,000,000)
    {
        std::vector<Trip> wi = generate_trips_custom(10000, DEFAULT_SEED, 1000000, 100);
        insertion_sort(wi, ReportKey::TIMESTAMP, NO_LIMIT);
        std::vector<Trip> wi_c = wi;
        counting_sort_range(wi_c, ReportKey::CITY_CODE, 1, 1000000, NO_LIMIT);
        assert(is_sorted_by_city_then_timestamp(wi_c) && verify_record_integrity(wi, wi_c));
        std::vector<Trip> wi_r = wi;
        radix_sort(wi_r, ReportKey::CITY_CODE, NO_LIMIT);
        assert(is_sorted_by_city_then_timestamp(wi_r) && verify_record_integrity(wi, wi_r));
        std::cout << "=== What-If Case 1 (city_code 1..1M) stability & integrity: PASS ===\n";
    }

    std::cout << "\nALL CORRECTNESS, INTEGRITY, AND STABILITY TESTS PASSED!\n";
    return 0;
}
