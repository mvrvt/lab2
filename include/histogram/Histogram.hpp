#pragma once

#include <cstddef>
#include <optional>
#include <utility>

#include "histogram/IntervalHistogram.hpp"
#include "types/Person.hpp"

struct YearPartition : IntervalPartition {
    YearPartition() = default;
    YearPartition(DynamicArray<int> bounds, bool include_last = false)
        : IntervalPartition{std::move(bounds), include_last} {}
    explicit YearPartition(IntervalPartition partition)
        : IntervalPartition(std::move(partition)) {}

    int GetLastIncludedYear() const { return GetLastIncludedValue(); }
};

struct HistogramSettings {
    int first_year;
    int last_year;
    int width;
    std::optional<YearPartition> custom_partition = std::nullopt; 
};

using HistogramBackend = DictionaryBackend;

class Histogram {
public:
    Histogram(const Sequence<Student>& students, const HistogramSettings& settings,
              HistogramBackend backend);

    const YearPartition& GetPartition() const;
    std::size_t GetFrequency(std::size_t interval_index) const;
    std::size_t GetOutsideCount() const;

private:
    YearPartition partition_;
    IntervalCounts counts_;
};

YearPartition BuildYearPartition(const HistogramSettings& settings);
