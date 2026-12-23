#pragma once

#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <memory>
#include <random>
#include <string>

#include "DictionaryBenchmark.hpp"
#include "histogram/IntervalHistogram.hpp"
#include "lab2_files/ArraySequence.hpp"

struct RequestKey {
    std::string method;
    std::string path;

    bool operator<(const RequestKey& other) const;
    bool operator==(const RequestKey& other) const;
};

struct RequestKeyHash {
    std::size_t operator()(const RequestKey& key) const;
};

struct HttpRequest {
    RequestKey key;
    int status_code;
    int duration_ms;
};

struct RequestStats {
    std::size_t count = 0;
    std::size_t client_errors = 0;
    std::size_t server_errors = 0;
    std::uint64_t total_ms = 0;
    int max_ms = 0;

    double AverageMs() const;
    double ErrorPercent() const;
    bool operator==(const RequestStats& other) const;
};

struct HttpSettings {
    int upper_ms = 500; // правая граница диапазона не включается
    int width_ms = 100;
};

MutableArraySequence<HttpRequest> ReadHttpRequests(std::istream& input);
void GenerateHttpLog(std::ostream& output, std::size_t count, std::mt19937& random);

class HttpAnalysis {
public:
    HttpAnalysis(const Sequence<HttpRequest>& requests, HttpSettings settings,
                 DictionaryBackend backend);

    const IntervalPartition& GetPartition() const { return partition_; }
    std::size_t GetFrequency(std::size_t index) const { return histogram_.GetFrequency(index); }
    std::size_t GetOutsideCount() const { return histogram_.GetOutsideCount(); }
    const DynamicArray<RequestKey>& GetEndpoints() const { return endpoints_; }
    const RequestStats& GetStats(const RequestKey& key) const { return stats_->Get(key); }
    const RequestStats& GetTotal() const { return total_; }

private:
    IntervalPartition partition_;
    IntervalCounts histogram_;
    std::unique_ptr<IDictionary<RequestKey, RequestStats>> stats_;
    DynamicArray<RequestKey> endpoints_;
    RequestStats total_;
};

DictionaryTimings CompareHttpDictionaries(const Sequence<HttpRequest>& requests,
                                         HttpSettings settings);
void WriteHttpBenchmarkCsv(std::ostream& output, const HttpAnalysis& analysis,
                           HttpSettings settings, DictionaryTimings timings);
