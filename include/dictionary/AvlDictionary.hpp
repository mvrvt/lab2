#ifndef LAB2_AVL_DICTIONARY_HPP
#define LAB2_AVL_DICTIONARY_HPP

#include "dictionary/IDictionary.hpp"
#include "tree/BinarySearchTree.hpp"

template <typename TKey, typename TValue>
class AvlDictionary final : public IDictionary<TKey, TValue> { 
public:
    std::size_t GetCount() const override;
    std::optional<std::size_t> GetCapacity() const override; 

    void Add(const TKey& key, const TValue& value) override;
    void Remove(const TKey& key) override;

    TValue* TryGet(const TKey& key) override; //TODO: Что такое TryGet()? Что делает этот метод?
    const TValue* TryGet(const TKey& key) const override;

private:
    BinarySearchTree<TKey, TValue> tree_{Balancing::kAvl}; //TODO: Почему в HashDictionary у нас много полей, а в AvlDictionary только tree_? 
};

#include "AvlDictionary.tpp"
#endif
