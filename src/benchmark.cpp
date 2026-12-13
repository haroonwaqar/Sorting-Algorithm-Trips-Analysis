#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#else
#include <sys/utsname.h>
#endif

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "comparison_sorts.h"
#include "dataset_generator.h"
#include "linear_sorts.h"
#include "trip.h"

namespace fs = std::filesystem;

struct AlgoSpec {
    std::string name;
    bool stable;
    std::function<void(std::vector<Trip>&, Clock::time_point)> sort_fn;
    std::function<size_t(const std::vector<Trip>&)> extra_bytes_fn;
};

struct ReportSpec {
    std::string id;
    std::string title;
    bool requires_r1_input;
    std::function<bool(const std::vector<Trip>&)> verify_fn;
    std::vector<AlgoSpec> algos;
};

struct CellResult {
    std::string avg_ms_str;  // e.g. "12.3456" or "DNF"
    size_t extra_bytes = 0;
    bool stable = false;
    bool verified = false;
};

static std::string machine_info() {
    std::ostringstream info;
#ifdef _WIN32
    info << "OS: Windows";
#else
    utsname u{};
    if (uname(&u) == 0) {
        info << "OS: " << u.sysname << " " << u.release << " " << u.machine;
    } else {
        info << "OS: POSIX";
    }
#endif
#ifdef __VERSION__
    info << " | Compiler: g++ " << __VERSION__;
#endif
    return info.str();
}

static std::vector<ReportSpec> build_report_specs() {
    // R1: Trip log (timestamp)
    ReportSpec r1{
        "R1", "R1: Trip Log (timestamp)", false, is_sorted_by_timestamp,
        {
            {"Insertion", true,
             [](std::vector<Trip>& A, Clock::time_point d) { insertion_sort(A, ReportKey::TIMESTAMP, d); },
             [](const std::vector<Trip>& A) { return insertion_sort_extra_bytes(A.size()); }},
            {"Counting", true,
             [](std::vector<Trip>& A, Clock::time_point d) { counting_sort(A, ReportKey::TIMESTAMP, d); },
             [](const std::vector<Trip>& A) { return counting_sort_extra_bytes(A.size(), ReportKey::TIMESTAMP); }},
            {"Radix", true,
             [](std::vector<Trip>& A, Clock::time_point d) { radix_sort(A, ReportKey::TIMESTAMP, d); },
             [](const std::vector<Trip>& A) { return radix_sort_extra_bytes(A.size()); }},
            {"Merge", true,
             [](std::vector<Trip>& A, Clock::time_point d) { merge_sort(A, ReportKey::TIMESTAMP, d); },
             [](const std::vector<Trip>& A) { return merge_sort_extra_bytes(A.size()); }},
            {"Heap", false,
             [](std::vector<Trip>& A, Clock::time_point d) { heap_sort(A, ReportKey::TIMESTAMP, d); },
             [](const std::vector<Trip>& A) { return heap_sort_extra_bytes(A.size()); }},
            {"Quick", false,
             [](std::vector<Trip>& A, Clock::time_point d) { quick_sort(A, ReportKey::TIMESTAMP, d); },
             [](const std::vector<Trip>& A) { return quick_sort_extra_bytes(A.size(), true); }},
        }};

    // R2: City report (city_code; assumes R1 has already been produced -> MUST BE STABLE)
    ReportSpec r2{
        "R2", "R2: City Report (city_code, stable)", true, is_sorted_by_city_then_timestamp,
        {
            {"Counting", true,
             [](std::vector<Trip>& A, Clock::time_point d) { counting_sort(A, ReportKey::CITY_CODE, d); },
             [](const std::vector<Trip>& A) { return counting_sort_extra_bytes(A.size(), ReportKey::CITY_CODE); }},
            {"Radix", true,
             [](std::vector<Trip>& A, Clock::time_point d) { radix_sort(A, ReportKey::CITY_CODE, d); },
             [](const std::vector<Trip>& A) { return radix_sort_extra_bytes(A.size()); }},
            {"Merge", true,
             [](std::vector<Trip>& A, Clock::time_point d) { merge_sort(A, ReportKey::CITY_CODE, d); },
             [](const std::vector<Trip>& A) { return merge_sort_extra_bytes(A.size()); }},
            {"Insertion", true,
             [](std::vector<Trip>& A, Clock::time_point d) { insertion_sort(A, ReportKey::CITY_CODE, d); },
             [](const std::vector<Trip>& A) { return insertion_sort_extra_bytes(A.size()); }},
        }};

    // R3: Pricing report (fare)
    ReportSpec r3{
        "R3", "R3: Pricing Report (fare)", false, is_sorted_by_fare,
        {
            {"Bucket", true,
             [](std::vector<Trip>& A, Clock::time_point d) { bucket_sort_fare(A, d); },
             [](const std::vector<Trip>& A) { return measure_bucket_sort_extra_bytes(A); }},
            {"Radix", true,
             [](std::vector<Trip>& A, Clock::time_point d) { radix_sort(A, ReportKey::FARE, d); },
             [](const std::vector<Trip>& A) { return radix_sort_extra_bytes(A.size()); }},
            {"Quick", false,
             [](std::vector<Trip>& A, Clock::time_point d) { quick_sort(A, ReportKey::FARE, d); },
             [](const std::vector<Trip>& A) { return quick_sort_extra_bytes(A.size(), false); }},
            {"Merge", true,
             [](std::vector<Trip>& A, Clock::time_point d) { merge_sort(A, ReportKey::FARE, d); },
             [](const std::vector<Trip>& A) { return merge_sort_extra_bytes(A.size()); }},
            {"Heap", false,
             [](std::vector<Trip>& A, Clock::time_point d) { heap_sort(A, ReportKey::FARE, d); },
             [](const std::vector<Trip>& A) { return heap_sort_extra_bytes(A.size()); }},
        }};

    // R4: Audit report (trip_id)
    ReportSpec r4{
        "R4", "R4: Audit Report (trip_id)", false, is_sorted_by_trip_id,
        {
            {"Radix", true,
             [](std::vector<Trip>& A, Clock::time_point d) { radix_sort(A, ReportKey::TRIP_ID, d); },
             [](const std::vector<Trip>& A) { return radix_sort_extra_bytes(A.size()); }},
            {"Quick", false,
             [](std::vector<Trip>& A, Clock::time_point d) { quick_sort(A, ReportKey::TRIP_ID, d); },
             [](const std::vector<Trip>& A) { return quick_sort_extra_bytes(A.size(), false); }},
            {"Merge", true,
             [](std::vector<Trip>& A, Clock::time_point d) { merge_sort(A, ReportKey::TRIP_ID, d); },
             [](const std::vector<Trip>& A) { return merge_sort_extra_bytes(A.size()); }},
            {"Heap", false,
             [](std::vector<Trip>& A, Clock::time_point d) { heap_sort(A, ReportKey::TRIP_ID, d); },
             [](const std::vector<Trip>& A) { return heap_sort_extra_bytes(A.size()); }},
        }};

    return {r1, r2, r3, r4};
}

static std::string format_mb(size_t bytes) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(4) << (static_cast<double>(bytes) / (1024.0 * 1024.0));
    return oss.str();
}

static void save_csv(const std::string& out_dir,
                     const std::vector<ReportSpec>& reports,
                     const std::vector<int>& sizes,
                     const std::map<std::string, std::map<int, std::map<std::string, CellResult>>>& table) {
    std::ofstream f(out_dir + "/results.csv");
    f << "Report,Size,Algorithm,AvgMs,ExtraBytes,ExtraMB,Stable,Verified\n";
    for (const auto& rep : reports) {
        for (int n : sizes) {
            for (const auto& algo : rep.algos) {
                auto it_r = table.find(rep.id);
                if (it_r == table.end()) continue;
                auto it_n = it_r->second.find(n);
                if (it_n == it_r->second.end()) continue;
                auto it_a = it_n->second.find(algo.name);
                if (it_a == it_n->second.end()) continue;
                const CellResult& c = it_a->second;
                f << rep.id << "," << n << "," << algo.name << "," << c.avg_ms_str << ","
                  << c.extra_bytes << "," << format_mb(c.extra_bytes) << ","
                  << (c.stable ? "Yes" : "No") << "," << (c.verified ? "True" : "False") << "\n";
            }
        }
    }
}

static void save_markdown_tables(const std::string& out_dir,
                                 const std::vector<ReportSpec>& reports,
                                 const std::vector<int>& sizes,
                                 const std::map<std::string, std::map<int, std::map<std::string, CellResult>>>& table) {
    std::ostringstream out;
    for (const auto& rep : reports) {
        out << "\n### " << rep.title << " — Average Time (ms)\n\n";
        out << "| Records (n) |";
        for (const auto& algo : rep.algos) out << " " << algo.name << " |";
        out << "\n|---|";
        for (size_t i = 0; i < rep.algos.size(); ++i) out << "---|";
        out << "\n";
        for (int n : sizes) {
            out << "| " << n << " |";
            for (const auto& algo : rep.algos) {
                out << " " << table.at(rep.id).at(n).at(algo.name).avg_ms_str << " |";
            }
            out << "\n";
        }

        out << "\n#### " << rep.id << " Extra Memory Used (MB beyond input array)\n\n";
        out << "| Records (n) |";
        for (const auto& algo : rep.algos) out << " " << algo.name << " |";
        out << "\n|---|";
        for (size_t i = 0; i < rep.algos.size(); ++i) out << "---|";
        out << "\n";
        for (int n : sizes) {
            out << "| " << n << " |";
            for (const auto& algo : rep.algos) {
                out << " " << format_mb(table.at(rep.id).at(n).at(algo.name).extra_bytes) << " MB |";
            }
            out << "\n";
        }
    }
    std::ofstream(out_dir + "/tables.md") << out.str();
}

int main(int argc, char* argv[]) {
    std::vector<int> sizes = {10000, 100000, 1000000};
    int trials = 3;
    double timeout_seconds = 300.0;
    uint32_t seed = DEFAULT_SEED;
    std::string out_dir = "results";

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--sizes") {
            sizes.clear();
            while (i + 1 < argc && argv[i + 1][0] != '-') {
                sizes.push_back(std::atoi(argv[++i]));
            }
        } else if (arg == "--trials" && i + 1 < argc) {
            trials = std::atoi(argv[++i]);
        } else if (arg == "--timeout" && i + 1 < argc) {
            timeout_seconds = std::atof(argv[++i]);
        } else if (arg == "--seed" && i + 1 < argc) {
            seed = static_cast<uint32_t>(std::strtoul(argv[++i], nullptr, 10));
        } else if (arg == "--out" && i + 1 < argc) {
            out_dir = argv[++i];
        }
    }

    fs::create_directories(out_dir);

    std::vector<ReportSpec> reports = build_report_specs();
    std::map<std::string, std::map<int, std::map<std::string, CellResult>>> results;

    std::ofstream log(out_dir + "/verification_log.txt");
    std::string info = machine_info();
    log << info << " | seed=" << seed << " | sizeof(Trip)=" << sizeof(Trip) << " bytes\n\n";
    std::cout << info << " | seed=" << seed << " | sizeof(Trip)=" << sizeof(Trip) << " bytes\n";

    // Pre-generate base trial datasets (raw) and R1-sorted trial datasets for each size
    // so every algorithm across all reports uses identical trial inputs.
    for (int n : sizes) {
        std::cout << "\n==========================================================\n";
        std::cout << "Generating " << trials << " trial datasets for n = " << n << "...\n";
        std::vector<std::vector<Trip>> raw_trials(trials);
        std::vector<std::vector<Trip>> r1_trials(trials);
        for (int t = 0; t < trials; ++t) {
            raw_trials[t] = generate_trips(n, seed + static_cast<uint32_t>(t));
            r1_trials[t] = raw_trials[t];
            insertion_sort(r1_trials[t], ReportKey::TIMESTAMP, Clock::time_point::max());
        }

        for (const auto& rep : reports) {
            std::cout << "\n--- " << rep.title << " (n = " << n << ") ---\n";
            const auto& inputs = rep.requires_r1_input ? r1_trials : raw_trials;

            for (const auto& algo : rep.algos) {
                // Skip if a smaller size for the same (report, algo) already hit DNF
                bool previously_dnf = false;
                for (int prev_n : sizes) {
                    if (prev_n >= n) break;
                    if (results[rep.id][prev_n][algo.name].avg_ms_str == "DNF") {
                        previously_dnf = true;
                        break;
                    }
                }

                size_t extra_bytes = algo.extra_bytes_fn(inputs[0]);
                if (previously_dnf) {
                    results[rep.id][n][algo.name] = {"DNF", extra_bytes, algo.stable, false};
                    log << rep.id << " n=" << n << " " << algo.name << ": DNF (skipped after smaller DNF)\n";
                    std::cout << "  " << std::left << std::setw(11) << algo.name
                              << " DNF (skipped after smaller DNF)\n";
                    continue;
                }

                // Untimed warm-up run
                bool dnf = false;
                try {
                    std::vector<Trip> warmup = inputs[0];
                    auto dl = Clock::now() + std::chrono::duration_cast<Clock::duration>(
                                                 std::chrono::duration<double>(timeout_seconds));
                    algo.sort_fn(warmup, dl);
                } catch (const TimeoutError&) {
                    dnf = true;
                }

                double total_ms = 0.0;
                bool all_verified = true;
                for (int t = 0; t < trials && !dnf; ++t) {
                    std::vector<Trip> work = inputs[t];
                    auto t0 = Clock::now();
                    auto dl = t0 + std::chrono::duration_cast<Clock::duration>(
                                       std::chrono::duration<double>(timeout_seconds));
                    try {
                        algo.sort_fn(work, dl);
                    } catch (const TimeoutError&) {
                        dnf = true;
                        break;
                    }
                    auto t1 = Clock::now();
                    total_ms += std::chrono::duration<double, std::milli>(t1 - t0).count();

                    bool ok_sort = rep.verify_fn(work);
                    bool ok_int = verify_record_integrity(inputs[t], work);
                    bool ok = ok_sort && ok_int;
                    log << rep.id << " n=" << n << " " << algo.name << " trial " << (t + 1)
                        << ": sorted=" << (ok_sort ? "True" : "False")
                        << ", integrity=" << (ok_int ? "True" : "False") << "\n";
                    if (!ok) {
                        all_verified = false;
                        std::cerr << "ERROR: Verification failed for " << rep.id << " "
                                  << algo.name << " at n=" << n << "!\n";
                        std::exit(1);
                    }
                }

                if (dnf) {
                    results[rep.id][n][algo.name] = {"DNF", extra_bytes, algo.stable, false};
                    log << rep.id << " n=" << n << " " << algo.name << ": DNF\n";
                    std::cout << "  " << std::left << std::setw(11) << algo.name << " DNF\n";
                } else {
                    std::ostringstream ms_ss;
                    ms_ss << std::fixed << std::setprecision(4) << (total_ms / trials);
                    results[rep.id][n][algo.name] = {ms_ss.str(), extra_bytes, algo.stable, all_verified};
                    std::cout << "  " << std::left << std::setw(11) << algo.name
                              << std::right << std::setw(12) << ms_ss.str() << " ms"
                              << " | extra=" << std::setw(8) << format_mb(extra_bytes) << " MB"
                              << " | verified=True\n";
                }
                log.flush();
                save_csv(out_dir, reports, sizes, results);
            }
        }
    }

    save_markdown_tables(out_dir, reports, sizes, results);
    std::cout << "\nSaved results to " << out_dir << "/results.csv, "
              << out_dir << "/tables.md, and " << out_dir << "/verification_log.txt\n";
    return 0;
}
