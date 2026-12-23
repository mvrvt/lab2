#pragma once

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <stdexcept>
#include <utility>

#include "dictionary/MakeDictionary.hpp"
#include "lab2_files/DynamicArray.hpp"

inline constexpr std::size_t kBenchmarkRuns = 7;

struct DictionaryTimings {
    double avl_us;
    double hash_us;
};

template <typename Build, typename Equal>
DictionaryTimings CompareDictionaryBackends(Build build, Equal equal) {
    using Clock = std::chrono::steady_clock;
    const auto timed_build = [&build](DictionaryBackend backend) {
        const auto start = Clock::now();
        auto result = build(backend);
        const auto elapsed = std::chrono::duration<double, std::micro>(Clock::now() - start);
        return std::pair{std::move(result), elapsed.count()};
    };

    DynamicArray<double> avl_times(kBenchmarkRuns);
    DynamicArray<double> hash_times(kBenchmarkRuns);
    for (std::size_t i = 0; i < kBenchmarkRuns; ++i) {
        const bool avl_first = i % 2 == 0;
        const auto first = timed_build(avl_first ? DictionaryBackend::kAvl : DictionaryBackend::kHash);
        const auto second = timed_build(avl_first ? DictionaryBackend::kHash : DictionaryBackend::kAvl);
        if (!equal(first.first, second.first)) {
            throw std::logic_error("Словари дали разные результаты");
        }
        avl_times[i] = avl_first ? first.second : second.second;
        hash_times[i] = avl_first ? second.second : first.second;
    }

    std::sort(avl_times.begin(), avl_times.end());
    std::sort(hash_times.begin(), hash_times.end());
    const std::size_t middle = kBenchmarkRuns / 2;
    return {avl_times[middle], hash_times[middle]};
}
