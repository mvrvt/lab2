#pragma once

#include <cstddef>
#include <memory>
#include <optional>

#include "dictionary/IDictionary.hpp"
#include "lab2_files/DynamicArray.hpp"
#include "lab2_files/Sequence.hpp"
#include "types/Person.hpp"

struct YearPartition {
    DynamicArray<int> boundaries;
    bool include_last_boundary = false;

    std::size_t GetIntervalCount() const;
    int GetLastIncludedYear() const;
};

struct HistogramSettings {
    int first_year;
    int last_year;
    int width;
    std::optional<YearPartition> custom_partition = std::nullopt; 
};

enum class HistogramBackend { kAvl, kHash };

// Каждый ключ это индекс интервала в итоговом partition.
using HistogramCounts = IDictionary<std::size_t, std::size_t>;

class Histogram {
public:
    Histogram(const Sequence<Student>& students, const HistogramSettings& settings,
              HistogramBackend backend);

    const YearPartition& GetPartition() const;
    std::size_t GetFrequency(std::size_t interval_index) const;
    std::size_t GetOutsideCount() const;

private:
    YearPartition partition_;
    std::unique_ptr<HistogramCounts> counts_;
    std::size_t outside_count_ = 0;
};

YearPartition BuildYearPartition(const HistogramSettings& settings);
