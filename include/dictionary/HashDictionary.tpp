#ifndef LAB2_HASH_DICTIONARY_TPP
#define LAB2_HASH_DICTIONARY_TPP

#include "HashDictionary.hpp"

#include <limits>
#include <memory>
#include <stdexcept>
#include <optional>
#include <utility>

template <typename TKey, typename TValue, typename THash>
HashDictionary<TKey, TValue, THash>::HashDictionary(
    std::size_t initial_capacity, THash hash)
    : hash_(std::move(hash)),
      initial_capacity_(initial_capacity),
      buckets_(initial_capacity) {
    if (initial_capacity == 0) {
        throw std::invalid_argument("HashDictionary: capacity must be positive");
    }
}

template <typename TKey, typename TValue, typename THash>
auto HashDictionary<TKey, TValue, THash>::GetCount() const -> CountType {
    return this->ToCountType(count_);
}

template <typename TKey, typename TValue, typename THash>
std::optional<std::size_t> HashDictionary<TKey, TValue, THash>::GetCapacity() const {
    return buckets_.GetCount();
}

template <typename TKey, typename TValue, typename THash>
std::size_t HashDictionary<TKey, TValue, THash>::BucketIndex(
    const TKey& key, std::size_t capacity) const {
    return hash_(key) % capacity;
}

template <typename TKey, typename TValue, typename THash>
TValue* HashDictionary<TKey, TValue, THash>::TryGet(const TKey& key) {
    const std::size_t index = BucketIndex(key, buckets_.GetCount());
    for (Entry& entry : buckets_[index]) {
        if (entry.key == key) {
            return std::addressof(entry.value);
        }
    }
    return nullptr;
}

template <typename TKey, typename TValue, typename THash>
const TValue* HashDictionary<TKey, TValue, THash>::TryGet(const TKey& key) const {
    const std::size_t index = BucketIndex(key, buckets_.GetCount());
    for (const Entry& entry : buckets_[index]) {
        if (entry.key == key) {
            return std::addressof(entry.value);
        }
    }
    return nullptr;
}

template <typename TKey, typename TValue, typename THash>
void HashDictionary<TKey, TValue, THash>::Add(const TKey& key, const TValue& value) {
    if (TryGet(key) != nullptr) {
        throw std::invalid_argument("HashDictionary::Add: key already exists");
    }

    const std::size_t capacity = buckets_.GetCount();
    if (count_ == capacity) {
        if (capacity > std::numeric_limits<std::size_t>::max() / 2) {
            throw std::length_error("HashDictionary: capacity overflow");
        }

        const std::size_t new_capacity = capacity * 2;
        Buckets expanded = RebuildBuckets(new_capacity);
        expanded[BucketIndex(key, new_capacity)].Append(Entry{key, value});
        buckets_.Swap(expanded);
    } else {
        buckets_[BucketIndex(key, capacity)].Append(Entry{key, value});
    }
    ++count_;
}

template <typename TKey, typename TValue, typename THash>
void HashDictionary<TKey, TValue, THash>::Remove(const TKey& key) {
    const std::size_t capacity = buckets_.GetCount();
    Bucket& bucket = buckets_[BucketIndex(key, capacity)];
    std::size_t position = 0;

    for (const Entry& entry : bucket) {
        if (entry.key == key) {
            if (capacity > initial_capacity_ && count_ - 1 <= capacity / 4) { 
                Buckets smaller = RebuildBuckets(capacity / 2, std::addressof(entry));
                buckets_.Swap(smaller);
            } else {
                bucket.RemoveAt(position);
            }
            --count_;
            return;
        }
        ++position;
    }
    throw std::out_of_range("HashDictionary::Remove: key not found");
}

template <typename TKey, typename TValue, typename THash>
typename HashDictionary<TKey, TValue, THash>::Buckets
HashDictionary<TKey, TValue, THash>::RebuildBuckets(std::size_t capacity, const Entry* excluded) const {
    Buckets result(capacity);
    for (const Bucket& bucket : buckets_) {
        for (const Entry& entry : bucket) {
            if (std::addressof(entry) != excluded) {
                result[BucketIndex(entry.key, capacity)].Append(entry);
            }
        }
    }
    return result;
}

#endif
