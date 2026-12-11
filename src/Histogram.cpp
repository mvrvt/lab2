#include "histogram/Histogram.hpp"

#include <algorithm>
#include <functional>
#include <stdexcept>

#include "dictionary/AvlDictionary.hpp"
#include "dictionary/HashDictionary.hpp"

bool YearRange::operator<(const YearRange& other) const {
    if (first_year != other.first_year) {
        return first_year < other.first_year;
    }
    return last_year < other.last_year;
}

bool YearRange::operator==(const YearRange& other) const { 
    return first_year == other.first_year && last_year == other.last_year;
}

namespace { 

struct YearRangeHash {
    std::size_t operator()(const YearRange& range) const {
        return std::hash<int>{}(range.first_year); 
    }
};

std::unique_ptr<HistogramCounts> MakeDictionary(HistogramBackend backend) {
    switch (backend) {
    case HistogramBackend::kAvl:
        return std::make_unique<AvlDictionary<YearRange, std::size_t>>();
    case HistogramBackend::kHash:
        return std::make_unique<HashDictionary<YearRange, std::size_t, YearRangeHash>>();
    }
    throw std::invalid_argument("Unknown histogram backend");
}

} // namespace

HistogramResult BuildHistogram(const Sequence<Student>& students,
                               const HistogramSettings& settings,
                               HistogramBackend backend) {
    if (settings.first_year < Person::kMinBirthYear ||
        settings.last_year > Person::kMaxBirthYear ||
        settings.first_year > settings.last_year ||
        settings.width <= 0) {
        throw std::invalid_argument("Invalid histogram settings");
    }

    HistogramResult result;
    result.counts = MakeDictionary(backend);

    for (int first = settings.first_year; first <= settings.last_year;) {
        const int last = first + std::min(settings.width - 1, settings.last_year - first);
        result.ranges.Append(YearRange{first, last});
        first = last + 1;
    }

    for (const Student& student : students) {
        const int year = student.birth_year;
        if (year < settings.first_year || year > settings.last_year) {
            ++result.outside_count;
            continue;
        }

        const auto index = static_cast<std::size_t>((year - settings.first_year) / settings.width); // вычисление интервала для данного year.
        const YearRange& range = result.ranges[index];

        if (auto* count = result.counts->TryGet(range)) {
            ++*count;
        } else {
            result.counts->Add(range, 1);
        }
    }

    for (const YearRange& range : result.ranges) {
        if (!result.counts->ContainsKey(range)) {
            result.counts->Add(range, 0);
        }
    }

    return result;
}
