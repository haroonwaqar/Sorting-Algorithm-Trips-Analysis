#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "comparison_sorts.h"
#include "dataset_generator.h"
#include "linear_sorts.h"
#include "trip.h"

namespace fs = std::filesystem;

static const Clock::time_point NO_LIMIT = Clock::time_point::max();

static void append_head_tail(std::ostringstream& out, const std::string& title,
                             const std::vector<Trip>& A, size_t count = 10) {
    out << title << " (n = " << A.size() << ")\n";
    out << "  First " << count << ":\n";
    for (size_t i = 0; i < count && i < A.size(); ++i) {
        out << "    [" << i << "] " << format_trip(A[i]) << "\n";
    }
    if (A.size() > count) {
        size_t start_tail = A.size() - std::min(count, A.size());
        out << "  Last " << (A.size() - start_tail) << ":\n";
        for (size_t i = start_tail; i < A.size(); ++i) {
            out << "    [" << i << "] " << format_trip(A[i]) << "\n";
        }
    }
    out << "\n";
}

int main() {
    fs::create_directories("results");

    const int N = 10000;
    std::vector<Trip> raw = generate_trips(N, DEFAULT_SEED);

    std::ostringstream out;
    std::string sep(76, '=');
    out << sep << "\n";
    out << "ASSIGNMENT 2 SAMPLE GENERATED & SORTED RECORDS (n = " << N
        << ", seed = " << DEFAULT_SEED << ")\n";
    out << sep << "\n\n";

    append_head_tail(out, "GENERATED UNSORTED DATASET", raw, 10);

    // R1: Trip log (Insertion Sort on timestamp)
    std::vector<Trip> r1 = raw;
    insertion_sort(r1, ReportKey::TIMESTAMP, NO_LIMIT);
    out << sep << "\n";
    out << "R1: TRIP LOG (sorted by timestamp via Insertion Sort)\n";
    out << "  is_sorted_by_timestamp = " << (is_sorted_by_timestamp(r1) ? "True" : "False")
        << " | integrity = " << (verify_record_integrity(raw, r1) ? "True" : "False") << "\n\n";
    append_head_tail(out, "R1 Output", r1, 10);

    // R2: City report (Counting Sort on city_code, starting from R1)
    std::vector<Trip> r2 = r1;
    counting_sort(r2, ReportKey::CITY_CODE, NO_LIMIT);
    out << sep << "\n";
    out << "R2: CITY REPORT (sorted by city_code via Counting Sort; input = R1)\n";
    out << "  is_sorted_by_city_then_timestamp = "
        << (is_sorted_by_city_then_timestamp(r2) ? "True" : "False")
        << " | integrity = " << (verify_record_integrity(r1, r2) ? "True" : "False") << "\n\n";
    append_head_tail(out, "R2 Output", r2, 10);

    // R3: Pricing report (Counting Sort on fare scaled to paisas)
    std::vector<Trip> r3 = raw;
    counting_sort(r3, ReportKey::FARE, NO_LIMIT);
    out << sep << "\n";
    out << "R3: PRICING REPORT (sorted by fare via Counting Sort on paisas)\n";
    out << "  is_sorted_by_fare = " << (is_sorted_by_fare(r3) ? "True" : "False")
        << " | integrity = " << (verify_record_integrity(raw, r3) ? "True" : "False") << "\n\n";
    append_head_tail(out, "R3 Output", r3, 10);

    // R4: Audit report (Flat-Array Bucket Sort on trip_id)
    std::vector<Trip> r4 = raw;
    bucket_sort_flat(r4, ReportKey::TRIP_ID, NO_LIMIT);
    out << sep << "\n";
    out << "R4: AUDIT REPORT (sorted by trip_id via Flat-Array Bucket Sort)\n";
    out << "  is_sorted_by_trip_id = " << (is_sorted_by_trip_id(r4) ? "True" : "False")
        << " | integrity = " << (verify_record_integrity(raw, r4) ? "True" : "False") << "\n\n";
    append_head_tail(out, "R4 Output", r4, 10);

    std::cout << out.str();
    std::ofstream("results/demo_samples_output.txt") << out.str();
    std::cout << "Saved results/demo_samples_output.txt\n";
    return 0;
}
