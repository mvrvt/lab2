#ifndef LAB2_IDICTIONARY_HPP
#define LAB2_IDICTIONARY_HPP

#include <cstddef>
#include <optional>

template <typename TKey, typename TValue>
class IDictionary {
public:
    virtual ~IDictionary() = default; //TODO: Разве это правильный элемент интерфейса?
    
    virtual std::size_t GetCount() const = 0;
    virtual std::optional<std::size_t> GetCapacity() const = 0;

    virtual void Add(const TKey& key, const TValue& value) = 0;
    virtual void Remove(const TKey& key) = 0;

    virtual TValue* TryGet(const TKey& key) = 0;
    virtual const TValue* TryGet(const TKey& key) const = 0;

    bool ContainsKey(const TKey& key) const;
    const TValue& Get(const TKey& key) const;
};

#include "IDictionary.tpp"
#endif
