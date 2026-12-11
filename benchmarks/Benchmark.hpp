#pragma once

#include <array>
#include <cstddef>
#include <iosfwd>

#include "histogram/Histogram.hpp"

enum class InputOrder { kAscending, kDescending, kShuffled };

inline constexpr std::size_t kBenchmarkRuns = 7;

struct BenchmarkRow {
    InputOrder order;
    double avl_us;
    double hash_us;
};

struct BenchmarkResult {
    HistogramSettings settings;
    std::size_t student_count;
    std::array<BenchmarkRow, 3> rows;
};

BenchmarkResult RunBenchmark(const Sequence<Student>& students,
                             const HistogramSettings& settings);
void WriteBenchmarkCsv(std::ostream& output, const BenchmarkResult& result);
