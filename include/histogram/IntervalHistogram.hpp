#pragma once

#include <algorithm>
#include <cstddef>
#include <memory>

#include "dictionary/MakeDictionary.hpp"
#include "lab2_files/DynamicArray.hpp"
#include "lab2_files/Sequence.hpp"

struct IntervalPartition {
    DynamicArray<int> boundaries;
    bool include_last_boundary = false;

    std::size_t GetIntervalCount() const;
    int GetLastIncludedValue() const;
};

IntervalPartition BuildIntervalPartition(int first, int last, int width);
void ValidateIntervalPartition(const IntervalPartition& partition);

using HistogramCounts = IDictionary<std::size_t, std::size_t>;

// Извлечение числового значения передаётся прикладным кодом.
class IntervalCounts {
public:
    template <typename T, typename Projection>
    IntervalCounts(const Sequence<T>& data, const IntervalPartition& partition,
                   DictionaryBackend backend, Projection extract)
        : counts_(MakeDictionary<std::size_t, std::size_t>(backend)) {
        ValidateIntervalPartition(partition);
        for (const T& item : data) {
            AddValue(partition, extract(item));
        }
        for (std::size_t index = 0; index < partition.GetIntervalCount(); ++index) {
            if (!counts_->ContainsKey(index)) {
                counts_->Add(index, 0);
            }
        }
    }

    std::size_t GetFrequency(std::size_t index) const { return counts_->Get(index); }
    std::size_t GetOutsideCount() const { return outside_count_; }

private:
    void AddValue(const IntervalPartition& partition, int value);

    std::unique_ptr<HistogramCounts> counts_;
    std::size_t outside_count_ = 0;
};

template <typename HistogramType>
bool SameHistogram(const HistogramType& first, const HistogramType& second) {
    const auto& a = first.GetPartition();
    const auto& b = second.GetPartition();
    if (first.GetOutsideCount() != second.GetOutsideCount() ||
        a.include_last_boundary != b.include_last_boundary ||
        !std::equal(a.boundaries.begin(), a.boundaries.end(),
                    b.boundaries.begin(), b.boundaries.end())) {
        return false;
    }
    for (std::size_t index = 0; index < a.GetIntervalCount(); ++index) {
        if (first.GetFrequency(index) != second.GetFrequency(index)) {
            return false;
        }
    }
    return true;
}
