#include "Benchmark.hpp"

#include <algorithm>
#include <chrono>
#include <iomanip>
#include <locale>
#include <random>
#include <sstream>
#include <stdexcept>
#include <utility>

#include "lab2_files/ArraySequence.hpp"

namespace {

using Clock = std::chrono::steady_clock;

struct TimedHistogram {
    HistogramResult histogram;
    double microseconds;
};

TimedHistogram TimeBuild(const Sequence<Student>& students,
                         const HistogramSettings& settings,
                         HistogramBackend backend) {
    const auto start = Clock::now();
    auto histogram = BuildHistogram(students, settings, backend);
    const auto finish = Clock::now();

    const auto elapsed = std::chrono::duration<double, std::micro>(finish - start);
    return {std::move(histogram), elapsed.count()};
}

bool SameHistogram(const HistogramResult& first, const HistogramResult& second) {
    if (first.outside_count != second.outside_count ||
        first.ranges.GetCount() != second.ranges.GetCount() ||
        first.counts->GetCount() != second.counts->GetCount()) {
        return false;
    }

    for (std::size_t i = 0; i < first.ranges.GetCount(); ++i) {
        const YearRange& range = first.ranges[i];
        if (!(range == second.ranges[i]) ||
            first.counts->Get(range) != second.counts->Get(range)) {
            return false;
        }
    }
    return true;
}

BenchmarkRow MeasureOrder(const Sequence<Student>& students,
                          const HistogramSettings& settings,
                          InputOrder order) {
    std::array<double, kBenchmarkRuns> avl_times{};
    std::array<double, kBenchmarkRuns> hash_times{};

    for (std::size_t i = 0; i < kBenchmarkRuns; ++i) {
        const bool avl_first = i % 2 == 0;
        const auto first_backend = avl_first ? HistogramBackend::kAvl : HistogramBackend::kHash;
        const auto second_backend = avl_first ? HistogramBackend::kHash : HistogramBackend::kAvl;

        const auto first = TimeBuild(students, settings, first_backend);
        const auto second = TimeBuild(students, settings, second_backend);
        if (!SameHistogram(first.histogram, second.histogram)) {
            throw std::logic_error("Словари дали разные результаты");
        }

        avl_times[i] = avl_first ? first.microseconds : second.microseconds;
        hash_times[i] = avl_first ? second.microseconds : first.microseconds;
    }

    std::sort(avl_times.begin(), avl_times.end());
    std::sort(hash_times.begin(), hash_times.end());
    const std::size_t middle = kBenchmarkRuns / 2;
    return {order, avl_times[middle], hash_times[middle]};
}

const char* CsvOrder(InputOrder order) {
    switch (order) {
    case InputOrder::kAscending: return "ascending";
    case InputOrder::kDescending: return "descending";
    case InputOrder::kShuffled: return "shuffled";
    }
    throw std::invalid_argument("Unknown input order");
}

} // namespace

BenchmarkResult RunBenchmark(const Sequence<Student>& students,
                             const HistogramSettings& settings) {
    MutableArraySequence<Student> ordered(students);
    const auto student_count = ordered.GetLength();
    const bool can_reorder = student_count > 1;

    if (can_reorder) {
        std::sort(ordered.begin(), ordered.end(), [](const Student& a, const Student& b) {
            return a.birth_year < b.birth_year;
        });
    }
    const auto ascending = MeasureOrder(ordered, settings, InputOrder::kAscending);

    if (can_reorder) {
        std::reverse(ordered.begin(), ordered.end());
    }
    const auto descending = MeasureOrder(ordered, settings, InputOrder::kDescending);

    if (can_reorder) {
        std::mt19937 random{42};
        std::shuffle(ordered.begin(), ordered.end(), random);
    }
    const auto shuffled = MeasureOrder(ordered, settings, InputOrder::kShuffled);

    return {settings, student_count, {ascending, descending, shuffled}};
}

void WriteBenchmarkCsv(std::ostream& output, const BenchmarkResult& result) {
    std::ostringstream csv;
    csv.imbue(std::locale::classic());
    csv << "order,students,first_year,last_year,interval_width,repetitions,avl_us,hash_us\n";
    csv << std::fixed << std::setprecision(3);

    for (const auto& row : result.rows) {
        csv << CsvOrder(row.order) << ',' << result.student_count << ','
            << result.settings.first_year << ',' << result.settings.last_year << ','
            << result.settings.width << ',' << kBenchmarkRuns << ','
            << row.avl_us << ',' << row.hash_us << '\n';
    }

    output << csv.str();
    if (!output) {
        throw std::runtime_error("Не удалось записать CSV");
    }
}
