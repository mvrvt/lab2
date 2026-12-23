#include "histogram/IntervalHistogram.hpp"

#include <algorithm>
#include <limits>
#include <stdexcept>

std::size_t IntervalPartition::GetIntervalCount() const {
    const auto size = boundaries.GetCount();
    return size == 0 ? 0 : size - 1;
}

int IntervalPartition::GetLastIncludedValue() const {
    return boundaries.GetLast() - (include_last_boundary ? 0 : 1);
}

void ValidateIntervalPartition(const IntervalPartition& partition) {
    const auto& boundaries = partition.boundaries;
    if (boundaries.GetCount() < 2) {
        throw std::invalid_argument("Укажи хотя бы две границы.");
    }
    if (std::adjacent_find(boundaries.begin(), boundaries.end(), [](int left, int right) {
            return left >= right;
        }) != boundaries.end()) {
        throw std::invalid_argument("Границы должны строго возрастать.");
    }
}

IntervalPartition BuildIntervalPartition(int first, int last, int width) {
    if (first > last || width <= 0 || last == std::numeric_limits<int>::max()) {
        throw std::invalid_argument("Проверь границы и ширину интервала.");
    }

    IntervalPartition partition;
    const int end = last + 1;
    while (first < end) {
        partition.boundaries.Append(first);
        first += static_cast<int>(std::min<long long>(width, static_cast<long long>(end) - first));
    }
    partition.boundaries.Append(end);
    return partition;
}

void IntervalCounts::AddValue(const IntervalPartition& partition, int value) {
    const auto& boundaries = partition.boundaries;
    if (value < boundaries.GetFirst() || value > partition.GetLastIncludedValue()) {
        ++outside_count_;
        return;
    }

    const auto upper = std::upper_bound(boundaries.begin(), boundaries.end(), value);
    const auto index = upper == boundaries.end()
        ? partition.GetIntervalCount() - 1
        : static_cast<std::size_t>(upper - boundaries.begin() - 1);

    if (auto* count = counts_->TryGet(index)) {
        ++*count;
    } else {
        counts_->Add(index, 1);
    }
}
