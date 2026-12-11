#ifndef LAB2_IDICTIONARY_TPP
#define LAB2_IDICTIONARY_TPP

#include "IDictionary.hpp"

#include <stdexcept>

template <typename TKey, typename TValue>
bool IDictionary<TKey, TValue>::ContainsKey(const TKey& key) const {
    return TryGet(key) != nullptr;
}

template <typename TKey, typename TValue>
const TValue& IDictionary<TKey, TValue>::Get(const TKey& key) const {
    const TValue* value = TryGet(key);
    if (value == nullptr) 
        throw std::out_of_range("IDictionary::Get: key not found");
    return *value;
}

#endif
