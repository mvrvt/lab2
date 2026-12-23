#include "Benchmark.hpp"

#include <algorithm>
#include <iomanip>
#include <locale>
#include <random>
#include <sstream>
#include <stdexcept>

#include "lab2_files/ArraySequence.hpp"

namespace {

BenchmarkRow MeasureOrder(const Sequence<Student>& students,
                          const HistogramSettings& settings,
                          InputOrder order) {
    const auto timings = CompareDictionaryBackends([&](DictionaryBackend backend) {
        return Histogram(students, settings, backend);
    }, SameHistogram<Histogram>);
    return {order, timings.avl_us, timings.hash_us};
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
    BenchmarkResult result{settings, student_count};

    if (can_reorder) {
        std::sort(ordered.begin(), ordered.end(), [](const Student& a, const Student& b) {
            return a.birth_year < b.birth_year;
        });
    }
    result.rows[0] = MeasureOrder(ordered, settings, InputOrder::kAscending);

    if (can_reorder) {
        std::reverse(ordered.begin(), ordered.end());
    }
    result.rows[1] = MeasureOrder(ordered, settings, InputOrder::kDescending);

    if (can_reorder) {
        std::mt19937 random{42};
        std::shuffle(ordered.begin(), ordered.end(), random);
    }
    result.rows[2] = MeasureOrder(ordered, settings, InputOrder::kShuffled);

    return result;
}

void WriteBenchmarkCsv(std::ostream& output, const BenchmarkResult& result) {
    std::ostringstream csv;
    csv.imbue(std::locale::classic());
    const auto& custom = result.settings.custom_partition;
    csv << "order,students,first_year,last_year,interval_width,repetitions,avl_us,hash_us";
    if (custom) {
        csv << ",interval_bounds,last_boundary_included";
    }
    csv << '\n';
    csv << std::fixed << std::setprecision(3);

    for (const auto& row : result.rows) {
        csv << CsvOrder(row.order) << ',' << result.student_count << ',';
        if (custom) {
            csv << custom->boundaries.GetFirst() << ',' << custom->GetLastIncludedYear() << ',';
        } else {
            csv << result.settings.first_year << ',' << result.settings.last_year << ','
                << result.settings.width;
        }
        csv << ',' << kBenchmarkRuns << ',' << row.avl_us << ',' << row.hash_us;
        if (custom) {
            csv << ',' << custom->boundaries.GetFirst();
            for (std::size_t i = 1; i < custom->boundaries.GetCount(); ++i) {
                csv << ' ' << custom->boundaries[i];
            }
            csv << ',' << custom->include_last_boundary;
        }
        csv << '\n';
    }

    output << csv.str();
    if (!output) {
        throw std::runtime_error("Не удалось записать CSV");
    }
}
