#pragma once

#include <cstddef>
#include <memory>

#include "dictionary/IDictionary.hpp"
#include "lab2_files/DynamicArray.hpp"
#include "lab2_files/Sequence.hpp"
#include "types/Person.hpp"

struct YearRange {
    int first_year;
    int last_year;

    bool operator<(const YearRange& other) const;
    bool operator==(const YearRange& other) const;
};

struct HistogramSettings {
    int first_year;
    int last_year;
    int width;
};

enum class HistogramBackend { kAvl, kHash };

using HistogramCounts = IDictionary<YearRange, std::size_t>;

struct HistogramResult {
    DynamicArray<YearRange> ranges;
    std::unique_ptr<HistogramCounts> counts;
    std::size_t outside_count = 0;
};

HistogramResult BuildHistogram(const Sequence<Student>& students,
                               const HistogramSettings& settings,
                               HistogramBackend backend);
