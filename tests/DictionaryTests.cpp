#include <gtest/gtest.h>

#include <cstddef>
#include <stdexcept>
#include <string>

#include "dictionary/AvlDictionary.hpp"
#include "dictionary/HashDictionary.hpp"

namespace {

void ExpectDictionaryOperations(IDictionary<int, std::string>& dictionary) {
    const auto& read_only = dictionary;
    EXPECT_EQ(dictionary.GetCount(), 0U);
    EXPECT_EQ(read_only.TryGet(4), nullptr);

    dictionary.Add(4, "four");
    dictionary.Add(7, "seven");
    EXPECT_EQ(dictionary.GetCount(), 2U);
    EXPECT_TRUE(read_only.ContainsKey(4));
    EXPECT_EQ(read_only.Get(4), "four");

    auto* value = dictionary.TryGet(4);
    ASSERT_NE(value, nullptr);
    *value = "updated";
    EXPECT_EQ(read_only.Get(4), "updated");
    EXPECT_THROW(dictionary.Add(4, "duplicate"), std::invalid_argument);
    EXPECT_EQ(dictionary.GetCount(), 2U);
    EXPECT_EQ(read_only.Get(4), "updated");

    dictionary.Remove(4);
    EXPECT_EQ(dictionary.GetCount(), 1U);
    EXPECT_FALSE(read_only.ContainsKey(4));
    EXPECT_EQ(read_only.Get(7), "seven");
    EXPECT_THROW(read_only.Get(4), std::out_of_range);
    EXPECT_THROW(dictionary.Remove(4), std::out_of_range);
}

TEST(AvlDictionaryTest, CommonOperations) {
    AvlDictionary<int, std::string> dictionary;
    ExpectDictionaryOperations(dictionary);
}

TEST(AvlDictionaryTest, RemovesKeyWithTwoChildren) {
    AvlDictionary<int, int> dictionary;
    for (int key : {4, 2, 6, 1, 3, 5, 7}) {
        dictionary.Add(key, key * 10);
    }

    dictionary.Remove(4);
    EXPECT_FALSE(dictionary.GetCapacity().has_value());
    EXPECT_FALSE(dictionary.ContainsKey(4));
    EXPECT_EQ(dictionary.GetCount(), 6U);
    for (int key : {1, 2, 3, 5, 6, 7}) {
        EXPECT_EQ(dictionary.Get(key), key * 10) << "key " << key;
    }
}

TEST(HashDictionaryTest, CommonOperations) {
    HashDictionary<int, std::string> dictionary;
    ExpectDictionaryOperations(dictionary);
}

struct SameBucketHash {
    std::size_t operator()(int) const { return 0; }
};

TEST(HashDictionaryTest, ResolvesCollisionsWithChains) {
    HashDictionary<int, int, SameBucketHash> dictionary(4);
    dictionary.Add(10, 1);
    dictionary.Add(20, 2);
    dictionary.Add(30, 3);

    EXPECT_EQ(dictionary.Get(20), 2);
    dictionary.Remove(20);
    EXPECT_FALSE(dictionary.ContainsKey(20));
    EXPECT_EQ(dictionary.Get(10), 1);
    EXPECT_EQ(dictionary.Get(30), 3);

    dictionary.Remove(10);
    EXPECT_EQ(dictionary.Get(30), 3);
}

TEST(HashDictionaryTest, PreservesEntriesAfterResize) {
    HashDictionary<int, int> dictionary(2);
    EXPECT_EQ(dictionary.GetCapacity(), 2U);
    for (int key = 0; key < 5; ++key) {
        dictionary.Add(key, key + 10);
    }
    EXPECT_EQ(dictionary.GetCapacity(), 8U);
    for (int key = 0; key < 5; ++key) {
        EXPECT_EQ(dictionary.Get(key), key + 10) << "key " << key;
    }

    for (int key : {4, 3, 2}) {
        dictionary.Remove(key);
    }
    EXPECT_EQ(dictionary.GetCapacity(), 4U);
    EXPECT_EQ(dictionary.Get(0), 10);
    EXPECT_EQ(dictionary.Get(1), 11);

    dictionary.Remove(1);
    dictionary.Remove(0);
    EXPECT_EQ(dictionary.GetCount(), 0U);
    EXPECT_EQ(dictionary.GetCapacity(), 2U);
}

TEST(HashDictionaryTest, RejectsZeroCapacity) {
    EXPECT_THROW((HashDictionary<int, int>(0)), std::invalid_argument);
}

} // namespace
