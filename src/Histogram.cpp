#include "histogram/Histogram.hpp"

#include <algorithm>
#include <stdexcept>

#include "dictionary/AvlDictionary.hpp"
#include "dictionary/HashDictionary.hpp"

namespace {

std::unique_ptr<HistogramCounts> MakeDictionary(HistogramBackend backend) {
    switch (backend) {
    case HistogramBackend::kAvl:
        return std::make_unique<AvlDictionary<std::size_t, std::size_t>>();
    case HistogramBackend::kHash:
        return std::make_unique<HashDictionary<std::size_t, std::size_t>>();
    }
    throw std::invalid_argument("Unknown histogram backend");
}

} // namespace

std::size_t YearPartition::GetIntervalCount() const {
    const auto size = boundaries.GetCount();
    return size == 0 ? 0 : size - 1;
}

int YearPartition::GetLastIncludedYear() const {
    return boundaries.GetLast() - (include_last_boundary ? 0 : 1);
}

YearPartition BuildYearPartition(const HistogramSettings& settings) {
    if (settings.custom_partition) {
        const auto& partition = *settings.custom_partition;
        const auto& boundaries = partition.boundaries;
        if (boundaries.GetCount() < 2) {
            throw std::invalid_argument("Укажи хотя бы две границы.");
        }
        const int last_allowed = Person::kMaxBirthYear + (partition.include_last_boundary ? 0 : 1);
        if (boundaries.GetFirst() < Person::kMinBirthYear || boundaries.GetLast() > last_allowed) {
            throw std::invalid_argument("Границы выходят за допустимый диапазон годов.");
        }
        if (std::adjacent_find(boundaries.begin(), boundaries.end(), [](int left, int right) {
                return left >= right;
            }) != boundaries.end()) {
            throw std::invalid_argument("Границы должны строго возрастать.");
        }
        return partition;
    }

    if (settings.first_year < Person::kMinBirthYear ||
        settings.last_year > Person::kMaxBirthYear ||
        settings.first_year > settings.last_year ||
        settings.width <= 0) {
        throw std::invalid_argument("Проверь начальный и конечный годы и ширину интервала.");
    }

    YearPartition partition;
    const int end = settings.last_year + 1;
    for (int first = settings.first_year; first < end;) {
        partition.boundaries.Append(first);
        first += std::min(settings.width, end - first);
    }
    partition.boundaries.Append(end);
    return partition;
}

Histogram::Histogram(const Sequence<Student>& students, const HistogramSettings& settings,
                     HistogramBackend backend)
    : partition_(BuildYearPartition(settings)), counts_(MakeDictionary(backend)) {
    const auto& boundaries = partition_.boundaries;
    const auto interval_count = partition_.GetIntervalCount();
    const int first_year = boundaries.GetFirst();
    const int last_year = partition_.GetLastIncludedYear();

    for (const Student& student : students) {
        const int year = student.birth_year;
        if (year < first_year || year > last_year) {
            ++outside_count_;
            continue;
        }

        const auto upper = std::upper_bound(boundaries.begin(), boundaries.end(), year);
        const auto index = upper == boundaries.end()
            ? interval_count - 1
            : static_cast<std::size_t>(upper - boundaries.begin() - 1);

        if (auto* count = counts_->TryGet(index)) {
            ++*count;
        } else {
            counts_->Add(index, 1);
        }
    }

    for (std::size_t index = 0; index < interval_count; ++index) {
        if (!counts_->ContainsKey(index)) {
            counts_->Add(index, 0);
        }
    }
}

const YearPartition& Histogram::GetPartition() const {
    return partition_;
}

std::size_t Histogram::GetFrequency(std::size_t interval_index) const {
    return counts_->Get(interval_index);
}

std::size_t Histogram::GetOutsideCount() const {
    return outside_count_;
}
