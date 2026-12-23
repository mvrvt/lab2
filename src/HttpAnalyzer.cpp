#include "http/HttpAnalyzer.hpp"

#include <algorithm>
#include <charconv>
#include <functional>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string_view>

namespace {

int ParseNumber(std::string_view text, int min, int max) {
    int value = 0;
    const auto parsed = std::from_chars(text.data(), text.data() + text.size(), value);
    if (parsed.ec != std::errc{} || parsed.ptr != text.data() + text.size() ||
        value < min || value > max) {
        throw std::invalid_argument("Некорректный HTTP-код или время ответа.");
    }
    return value;
}

bool ValidMethod(std::string_view method) {
    constexpr std::string_view token_chars =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!#$%&'*+-.^_`|~";
    return !method.empty() && method.find_first_not_of(token_chars) == std::string_view::npos;
}

void Record(RequestStats& stats, const HttpRequest& request) {
    if (request.status_code < 100 || request.status_code > 599 || request.duration_ms < 0) {
        throw std::invalid_argument("Некорректный HTTP-код или время ответа.");
    }
    const auto duration = static_cast<std::uint64_t>(request.duration_ms);
    if (duration > std::numeric_limits<std::uint64_t>::max() - stats.total_ms) {
        throw std::overflow_error("Переполнение суммарного времени ответа.");
    }
    ++stats.count;
    if (request.status_code >= 500) {
        ++stats.server_errors;
    } else if (request.status_code >= 400) {
        ++stats.client_errors;
    }
    stats.total_ms += duration;
    stats.max_ms = std::max(stats.max_ms, request.duration_ms);
}

IntervalPartition LatencyPartition(HttpSettings settings) {
    if (settings.upper_ms <= 0) {
        throw std::invalid_argument("Верхняя граница времени должна быть положительной.");
    }
    return BuildIntervalPartition(0, settings.upper_ms - 1, settings.width_ms);
}

bool SameAnalysis(const HttpAnalysis& first, const HttpAnalysis& second) {
    if (!SameHistogram(first, second) || !(first.GetTotal() == second.GetTotal()) ||
        first.GetEndpoints().GetCount() != second.GetEndpoints().GetCount()) {
        return false;
    }
    for (const auto& key : first.GetEndpoints()) {
        if (!(first.GetStats(key) == second.GetStats(key))) {
            return false;
        }
    }
    return true;
}

} // namespace

bool RequestKey::operator<(const RequestKey& other) const {
    return method == other.method ? path < other.path : method < other.method;
}

bool RequestKey::operator==(const RequestKey& other) const {
    return method == other.method && path == other.path;
}

std::size_t RequestKeyHash::operator()(const RequestKey& key) const {
    const auto method_hash = std::hash<std::string>{}(key.method);
    const auto path_hash = std::hash<std::string>{}(key.path);
    return method_hash ^ (path_hash + 0x9e3779b9U + (method_hash << 6) + (method_hash >> 2));
}

double RequestStats::AverageMs() const {
    return count == 0 ? 0.0 : static_cast<double>(total_ms) / count;
}

double RequestStats::ErrorPercent() const {
    return count == 0 ? 0.0 : 100.0 * (client_errors + server_errors) / count;
}

bool RequestStats::operator==(const RequestStats& other) const {
    return count == other.count && client_errors == other.client_errors &&
           server_errors == other.server_errors && total_ms == other.total_ms &&
           max_ms == other.max_ms;
}

MutableArraySequence<HttpRequest> ReadHttpRequests(std::istream& input) {
    MutableArraySequence<HttpRequest> requests;
    std::string line;
    for (std::size_t number = 1; std::getline(input, line); ++number) {
        if (number == 1 && line.compare(0, 3, "\xEF\xBB\xBF") == 0) {
            line.erase(0, 3);
        }
        std::istringstream row(line);
        RequestKey key;
        if (!(row >> key.method)) {
            continue;
        }
        try {
            std::string status, duration, extra;
            if (!(row >> key.path >> status >> duration) || row >> extra ||
                !ValidMethod(key.method) || (key.path.front() != '/' && key.path != "*")) {
                throw std::invalid_argument("Ожидается строка: метод /путь HTTP-код время_мс.");
            }
            const auto query = key.path.find('?');
            if (query != std::string::npos) {
                key.path.erase(query);
            }
            requests.Append(HttpRequest{key, ParseNumber(status, 100, 599),
                                       ParseNumber(duration, 0, std::numeric_limits<int>::max())});
        } catch (const std::invalid_argument& error) {
            throw std::invalid_argument("Строка " + std::to_string(number) + ". " + error.what());
        }
    }
    if (!input.eof() || input.bad()) {
        throw std::runtime_error("Не удалось прочитать журнал HTTP-запросов.");
    }
    return requests;
}

void GenerateHttpLog(std::ostream& output, std::size_t count, std::mt19937& random) {
    std::uniform_int_distribution<std::size_t> item(1, std::max<std::size_t>(1, count / 10));
    std::uniform_int_distribution<int> kind(0, 9);
    std::uniform_int_distribution<int> latency(5, 120);
    for (std::size_t i = 0; i < count; ++i) {
        const int type = kind(random);
        const int duration = latency(random);
        if (type <= 5) {
            output << "GET /api/items/" << item(random) << " 200 " << duration;
        } else if (type <= 7) {
            output << "POST /api/orders 201 " << duration + 100;
        } else if (type == 8) {
            output << "GET /api/items/" << item(random) << " 404 " << duration;
        } else {
            output << "POST /api/orders 503 " << duration + 400;
        }
        output << '\n';
    }
    if (!output) {
        throw std::runtime_error("Не удалось записать журнал HTTP-запросов.");
    }
}

HttpAnalysis::HttpAnalysis(const Sequence<HttpRequest>& requests, HttpSettings settings,
                           DictionaryBackend backend)
    : partition_(LatencyPartition(settings)),
      histogram_(requests, partition_, backend, [](const HttpRequest& request) {
          return request.duration_ms;
      }),
      stats_(MakeDictionary<RequestKey, RequestStats, RequestKeyHash>(backend)) {
    for (const auto& request : requests) {
        Record(total_, request);
        if (auto* existing = stats_->TryGet(request.key)) {
            Record(*existing, request);
        } else {
            RequestStats stats;
            Record(stats, request);
            stats_->Add(request.key, stats);
            endpoints_.Append(request.key);
        }
    }
}

DictionaryTimings CompareHttpDictionaries(const Sequence<HttpRequest>& requests,
                                         HttpSettings settings) {
    return CompareDictionaryBackends([&](DictionaryBackend backend) {
        return HttpAnalysis(requests, settings, backend);
    }, SameAnalysis);
}

void WriteHttpBenchmarkCsv(std::ostream& output, const HttpAnalysis& analysis,
                           HttpSettings settings, DictionaryTimings timings) {
    std::ostringstream csv;
    csv.imbue(std::locale::classic());
    csv << "requests,endpoints,upper_ms_exclusive,interval_width_ms,repetitions,avl_us,hash_us\n"
        << analysis.GetTotal().count << ',' << analysis.GetEndpoints().GetCount() << ','
        << settings.upper_ms << ',' << settings.width_ms << ',' << kBenchmarkRuns << ','
        << std::fixed << std::setprecision(3) << timings.avl_us << ',' << timings.hash_us << '\n';
    output << csv.str();
    if (!output) {
        throw std::runtime_error("Не удалось записать CSV");
    }
}
