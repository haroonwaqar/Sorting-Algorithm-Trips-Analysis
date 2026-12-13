#include "comparison_sorts.h"

#include <utility>  // std::swap, std::move

// Stop cleanly if the 5-minute deadline has passed.
static inline void check_deadline_step(int step, int mask, Clock::time_point deadline) {
    if ((step & mask) == 0 && Clock::now() > deadline) {
        throw TimeoutError();
    }
}

// ==========================================================
// (a) Insertion Sort — best O(n) on nearly sorted data, worst O(n^2)
//     In-place, O(1) extra space, STABLE.
// ==========================================================
void insertion_sort(std::vector<Trip>& A, ReportKey key, Clock::time_point deadline) {
    int n = static_cast<int>(A.size());
    for (int i = 1; i < n; ++i) {
        check_deadline_step(i, 63, deadline);
        Trip current = A[i];
        int j = i - 1;
        // Strict < keeps equal keys in their original order (stable).
        while (j >= 0 && trip_less(current, A[j], key)) {
            A[j + 1] = A[j];
            --j;
        }
        A[j + 1] = current;
    }
}

// ==========================================================
// (b) Merge Sort — O(n log n) in every case, O(n) extra space, STABLE.
// ==========================================================
static void merge_ranges(std::vector<Trip>& A, std::vector<Trip>& scratch,
                         int low, int mid, int high, ReportKey key) {
    int left_len = mid - low + 1;
    for (int i = 0; i < left_len; ++i) {
        scratch[i] = A[low + i];
    }

    int i = 0;
    int j = mid + 1;
    int k = low;
    while (i < left_len && j <= high) {
        // Take from left half on ties (!trip_less(R, L)) -> preserves stability.
        if (!trip_less(A[j], scratch[i], key)) {
            A[k++] = scratch[i++];
        } else {
            A[k++] = A[j++];
        }
    }
    while (i < left_len) {
        A[k++] = scratch[i++];
    }
}

static void merge_sort_rec(std::vector<Trip>& A, std::vector<Trip>& scratch,
                           int low, int high, ReportKey key,
                           int& calls, Clock::time_point deadline) {
    if (low >= high) return;
    check_deadline_step(++calls, 4095, deadline);
    int mid = low + (high - low) / 2;
    merge_sort_rec(A, scratch, low, mid, key, calls, deadline);
    merge_sort_rec(A, scratch, mid + 1, high, key, calls, deadline);
    merge_ranges(A, scratch, low, mid, high, key);
}

void merge_sort(std::vector<Trip>& A, ReportKey key, Clock::time_point deadline) {
    if (A.size() <= 1) return;
    // Allocate a single reusable half-size buffer (n/2 + 1) instead of allocating
    // temporary vectors at every recursion level.
    std::vector<Trip> scratch(A.size() / 2 + 1);
    int calls = 0;
    merge_sort_rec(A, scratch, 0, static_cast<int>(A.size()) - 1, key, calls, deadline);
}

// ==========================================================
// (c) Quick Sort — Lomuto partition with LAST element as pivot (from Assignment 1).
//     Average O(n log n), worst O(n^2) on sorted/nearly-sorted input, UNSTABLE.
// ==========================================================
static int lomuto_partition(std::vector<Trip>& A, int low, int high, ReportKey key) {
    Trip pivot = A[high];
    int i = low - 1;
    for (int j = low; j < high; ++j) {
        if (!trip_less(pivot, A[j], key)) {  // A[j] <= pivot
            ++i;
            std::swap(A[i], A[j]);
        }
    }
    std::swap(A[i + 1], A[high]);
    return i + 1;
}

static void quick_sort_rec(std::vector<Trip>& A, int low, int high, ReportKey key,
                           int& calls, Clock::time_point deadline) {
    while (low < high) {
        check_deadline_step(++calls, 255, deadline);
        int p = lomuto_partition(A, low, high, key);
        // Recurse into the smaller side and loop on the larger side (tail-call
        // elimination) so worst-case recursion stack stays O(log n) instead of O(n).
        if (p - low < high - p) {
            quick_sort_rec(A, low, p - 1, key, calls, deadline);
            low = p + 1;
        } else {
            quick_sort_rec(A, p + 1, high, key, calls, deadline);
            high = p - 1;
        }
    }
}

void quick_sort(std::vector<Trip>& A, ReportKey key, Clock::time_point deadline) {
    if (A.size() <= 1) return;
    int calls = 0;
    quick_sort_rec(A, 0, static_cast<int>(A.size()) - 1, key, calls, deadline);
}

// ==========================================================
// (d) Heap Sort — O(n log n) worst-case, O(1) extra space, UNSTABLE.
// ==========================================================
static void heapify_down(std::vector<Trip>& A, int n, int i, ReportKey key) {
    while (true) {
        int largest = i;
        int left = 2 * i + 1;
        int right = 2 * i + 2;
        if (left < n && trip_less(A[largest], A[left], key)) largest = left;
        if (right < n && trip_less(A[largest], A[right], key)) largest = right;
        if (largest == i) break;
        std::swap(A[i], A[largest]);
        i = largest;
    }
}

void heap_sort(std::vector<Trip>& A, ReportKey key, Clock::time_point deadline) {
    int n = static_cast<int>(A.size());
    for (int i = n / 2 - 1; i >= 0; --i) {
        check_deadline_step(i, 4095, deadline);
        heapify_down(A, n, i, key);
    }
    for (int i = n - 1; i > 0; --i) {
        check_deadline_step(i, 4095, deadline);
        std::swap(A[0], A[i]);
        heapify_down(A, i, 0, key);
    }
}

// ==========================================================
// Extra memory estimates (bytes beyond the input vector A)
// ==========================================================
size_t insertion_sort_extra_bytes(size_t) {
    return sizeof(Trip);  // O(1): single `current` record
}

size_t merge_sort_extra_bytes(size_t n) {
    // Reusable scratch buffer of n/2 + 1 Trip records + ~64 bytes/frame * log2(n) stack frames
    size_t stack_bytes = 0;
    for (size_t x = n; x > 1; x >>= 1) stack_bytes += 64;
    return (n / 2 + 1) * sizeof(Trip) + stack_bytes;
}

size_t quick_sort_extra_bytes(size_t n, bool) {
    // With tail-call elimination on the larger partition, recursion stack is O(log n)
    size_t stack_bytes = 0;
    for (size_t x = n; x > 1; x >>= 1) stack_bytes += 64;
    return sizeof(Trip) + stack_bytes;
}

size_t heap_sort_extra_bytes(size_t) {
    return sizeof(Trip);  // Iterative heapify_down -> strictly O(1) extra space
}
