#include "histogram/Histogram.hpp"

#include <stdexcept>

YearPartition BuildYearPartition(const HistogramSettings& settings) {
    if (settings.custom_partition) {
        const auto& partition = *settings.custom_partition;
        ValidateIntervalPartition(partition);
        const auto& boundaries = partition.boundaries;
        const int last_allowed = Person::kMaxBirthYear + (partition.include_last_boundary ? 0 : 1);
        if (boundaries.GetFirst() < Person::kMinBirthYear || boundaries.GetLast() > last_allowed) {
            throw std::invalid_argument("Границы выходят за допустимый диапазон годов.");
        }
        return partition;
    }

    if (settings.first_year < Person::kMinBirthYear ||
        settings.last_year > Person::kMaxBirthYear ||
        settings.first_year > settings.last_year || settings.width <= 0) {
        throw std::invalid_argument("Проверь начальный и конечный годы и ширину интервала.");
    }

    return YearPartition(BuildIntervalPartition(settings.first_year, settings.last_year,
                                                settings.width));
}

Histogram::Histogram(const Sequence<Student>& students, const HistogramSettings& settings,
                     HistogramBackend backend)
    : partition_(BuildYearPartition(settings)),
      counts_(students, partition_, backend, [](const Student& student) {
          return student.birth_year;
      }) {}

const YearPartition& Histogram::GetPartition() const {
    return partition_;
}

std::size_t Histogram::GetFrequency(std::size_t interval_index) const {
    return counts_.GetFrequency(interval_index);
}

std::size_t Histogram::GetOutsideCount() const {
    return counts_.GetOutsideCount();
}
