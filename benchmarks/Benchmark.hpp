#pragma once

#include <cstddef>
#include <iosfwd>

#include "DictionaryBenchmark.hpp"
#include "histogram/Histogram.hpp"
#include "lab2_files/DynamicArray.hpp"

enum class InputOrder { kAscending, kDescending, kShuffled };

struct BenchmarkRow {
    InputOrder order;
    double avl_us;
    double hash_us;
};

struct BenchmarkResult {
    HistogramSettings settings;
    std::size_t student_count;
    DynamicArray<BenchmarkRow> rows{3};
};

BenchmarkResult RunBenchmark(const Sequence<Student>& students,
                             const HistogramSettings& settings);
void WriteBenchmarkCsv(std::ostream& output, const BenchmarkResult& result);
