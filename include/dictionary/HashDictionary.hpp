#ifndef LAB2_HASH_DICTIONARY_HPP
#define LAB2_HASH_DICTIONARY_HPP

#include <cstddef> // std::size_t
#include <functional> // std::hash 
#include <optional> // std::optional

#include "dictionary/IDictionary.hpp"
#include "lab2_files/DynamicArray.hpp"
#include "lab2_files/LinkedList.hpp"

template <typename TKey, typename TValue, typename THash = std::hash<TKey>>
class HashDictionary final : public IDictionary<TKey, TValue> {
public:
    explicit HashDictionary(std::size_t initial_capacity = 8,
                            THash hash = THash{});

    HashDictionary(const HashDictionary&) = delete;
    HashDictionary& operator=(const HashDictionary&) = delete;

    using CountType = typename IDictionary<TKey, TValue>::CountType;

    CountType GetCount() const override;
    std::optional<std::size_t> GetCapacity() const override;

    void Add(const TKey& key, const TValue& value) override;
    void Remove(const TKey& key) override;

    TValue* TryGet(const TKey& key) override;
    const TValue* TryGet(const TKey& key) const override;

private:
    struct Entry {
        TKey key;
        TValue value;
    };

    using Bucket = LinkedList<Entry>;
    using Buckets = DynamicArray<Bucket>;

    std::size_t BucketIndex(const TKey& key, std::size_t capacity) const;
    Buckets RebuildBuckets(std::size_t capacity,
                           const Entry* excluded = nullptr) const;

    THash hash_;
    std::size_t initial_capacity_;
    Buckets buckets_;
    std::size_t count_ = 0;
};

#include "HashDictionary.tpp"

#endif
