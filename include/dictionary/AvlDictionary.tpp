#ifndef LAB2_AVL_DICTIONARY_TPP
#define LAB2_AVL_DICTIONARY_TPP

#include "AvlDictionary.hpp"

#include <stdexcept>

template <typename TKey, typename TValue>
auto AvlDictionary<TKey, TValue>::GetCount() const -> CountType {
    return this->ToCountType(tree_.GetCount());
}

template <typename TKey, typename TValue>
std::optional<std::size_t> AvlDictionary<TKey, TValue>::GetCapacity() const {
    return std::nullopt;
}

template <typename TKey, typename TValue>
void AvlDictionary<TKey, TValue>::Add(const TKey& key, const TValue& value) {
    tree_.Add(key, value);
}

template <typename TKey, typename TValue>
void AvlDictionary<TKey, TValue>::Remove(const TKey& key) {
    try {
        tree_.Remove(key);
    } catch (const ElementNotFound&) {
        throw std::out_of_range("AvlDictionary::Remove: key not found");
    }
}

template <typename TKey, typename TValue>
TValue* AvlDictionary<TKey, TValue>::TryGet(const TKey& key) {
    return tree_.TryGet(key);
}

template <typename TKey, typename TValue>
const TValue* AvlDictionary<TKey, TValue>::TryGet(const TKey& key) const { 
    return tree_.TryGet(key);
}

#endif
