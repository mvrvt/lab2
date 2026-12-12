#ifndef LAB2_AVL_DICTIONARY_HPP
#define LAB2_AVL_DICTIONARY_HPP

#include "dictionary/IDictionary.hpp"
#include "tree/BinarySearchTree.hpp"

template <typename TKey, typename TValue>
class AvlDictionary final : public IDictionary<TKey, TValue> { 
public:
    using CountType = typename IDictionary<TKey, TValue>::CountType;

    CountType GetCount() const override;
    std::optional<std::size_t> GetCapacity() const override; 

    void Add(const TKey& key, const TValue& value) override;
    void Remove(const TKey& key) override;

    TValue* TryGet(const TKey& key) override;
    const TValue* TryGet(const TKey& key) const override;

private:
    BinarySearchTree<TKey, TValue> tree_{Balancing::kAvl}; 
};

#include "AvlDictionary.tpp"
#endif
