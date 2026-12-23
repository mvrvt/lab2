#pragma once

#include <functional>
#include <memory>
#include <stdexcept>

#include "dictionary/AvlDictionary.hpp"
#include "dictionary/HashDictionary.hpp"

enum class DictionaryBackend { kAvl, kHash };

template <typename TKey, typename TValue, typename THash = std::hash<TKey>>
std::unique_ptr<IDictionary<TKey, TValue>> MakeDictionary(DictionaryBackend backend) {
    switch (backend) {
    case DictionaryBackend::kAvl:
        return std::make_unique<AvlDictionary<TKey, TValue>>();
    case DictionaryBackend::kHash:
        return std::make_unique<HashDictionary<TKey, TValue, THash>>();
    }
    throw std::invalid_argument("Unknown dictionary backend");
}
