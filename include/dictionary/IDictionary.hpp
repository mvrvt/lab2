#ifndef LAB2_IDICTIONARY_HPP
#define LAB2_IDICTIONARY_HPP

#include <cstddef>
#include <optional>

template <typename TKey, typename TValue>
class IDictionary {
public:
    using CountType = unsigned long;

    virtual ~IDictionary() = default; 
    
    virtual CountType GetCount() const = 0;
    virtual std::optional<std::size_t> GetCapacity() const = 0; 

    virtual void Add(const TKey& key, const TValue& value) = 0;
    virtual void Remove(const TKey& key) = 0;

    virtual TValue* TryGet(const TKey& key) = 0;
    virtual const TValue* TryGet(const TKey& key) const = 0;

    bool ContainsKey(const TKey& key) const;
    const TValue& Get(const TKey& key) const;

protected:
    static CountType ToCountType(std::size_t count); 
};

#include "IDictionary.tpp"
#endif
