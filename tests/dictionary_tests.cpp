#include "core/tree_dictionary.h"
#include <gtest/gtest.h>
#include <map>
#include <random>
#include <string>
#include <vector>

namespace {
    std::vector<int> collect_keys(const IDictionary<int, int>& dictionary) {
        std::vector<int> keys;
        auto iter = dictionary.get_enumerator();
        while (iter->move_next()) keys.push_back(iter->get_current().key);
        return keys;
    }
}

TEST(TreeDictionary, AddGetContains) {
    TreeDictionary<std::string, int> dictionary;
    EXPECT_EQ(dictionary.get_count(), 0u);

    dictionary.add("b", 2);
    dictionary.add("a", 1);
    EXPECT_EQ(dictionary.get_count(), 2u);
    EXPECT_TRUE(dictionary.contains_key("a"));
    EXPECT_FALSE(dictionary.contains_key("c"));
    EXPECT_EQ(dictionary.get("a"), 1);
}

TEST(TreeDictionary, GetGivesWritableValue) {
    TreeDictionary<std::string, int> dictionary;
    dictionary.add("b", 2);
    dictionary.get("b") = 20;
    EXPECT_EQ(dictionary.get("b"), 20);
}

TEST(TreeDictionary, DuplicateKeyIsRejected) {
    TreeDictionary<std::string, int> dictionary;
    dictionary.add("a", 1);
    EXPECT_THROW(dictionary.add("a", 5), std::invalid_argument);
    EXPECT_EQ(dictionary.get("a"), 1); // Старое значение не перезаписано
}

TEST(TreeDictionary, LookupOnlyNeedsTheKey) {
    struct Value {
        explicit Value(int number) : number(number) {}
        int number;
    };
    TreeDictionary<int, Value> dictionary;
    dictionary.add(1, Value(7));
    auto iter = dictionary.get_enumerator();
    ASSERT_TRUE(iter->move_next());
    dictionary.get(1).number = 9;
    EXPECT_EQ(iter->get_current().value.number, 9);
    dictionary.remove(1);
    EXPECT_FALSE(dictionary.contains_key(1));
    EXPECT_THROW(iter->reset(), std::logic_error);
}

TEST(TreeDictionary, MissingKeyThrows) {
    TreeDictionary<std::string, int> dictionary;
    EXPECT_THROW(dictionary.get("x"), std::out_of_range);
    EXPECT_THROW(dictionary.remove("x"), std::out_of_range);
}

// Случайные вставки и удаления против std::map: содержимое и порядок обхода совпадают
TEST(TreeDictionary, RandomOperationsMatchStdMap) {
    TreeDictionary<int, int> dictionary;
    std::map<int, int> expected;
    std::mt19937 random(7);
    for (int step = 0; step < 5000; step++) {
        int key = static_cast<int>(random() % 500);
        if (random() % 3 == 0) {
            if (expected.erase(key)) {
                dictionary.remove(key);
            } else {
                EXPECT_THROW(dictionary.remove(key), std::out_of_range);
            }
        } else if (expected.emplace(key, step).second) {
            dictionary.add(key, step);
        }
    }

    ASSERT_EQ(dictionary.get_count(), expected.size());
    std::vector<int> keys;
    for (const auto& [key, value] : expected) {
        keys.push_back(key);
        EXPECT_EQ(dictionary.get(key), value);
    }
    EXPECT_EQ(collect_keys(dictionary), keys);
}

TEST(TreeDictionary, CopyIsIndependent) {
    TreeDictionary<int, int> dictionary;
    for (int key = 0; key < 10; key++) dictionary.add(key, key * key);
    TreeDictionary<int, int> copy = dictionary;
    copy.remove(3);
    EXPECT_TRUE(dictionary.contains_key(3));
}

TEST(TreeDictionary, MoveEmptiesSource) {
    TreeDictionary<int, int> dictionary;
    for (int key = 0; key < 10; key++) dictionary.add(key, key * key);
    TreeDictionary<int, int> moved = std::move(dictionary);
    EXPECT_EQ(moved.get_count(), 10u);
    EXPECT_EQ(dictionary.get_count(), 0u);

    dictionary.add(1, 1); // Перемещённым словарём можно пользоваться дальше
    EXPECT_EQ(dictionary.get(1), 1);
}

TEST(TreeDictionary, EnumeratorInvalidatedByChange) {
    TreeDictionary<int, int> dictionary;
    dictionary.add(1, 1);
    auto iter = dictionary.get_enumerator();
    dictionary.add(2, 2);
    EXPECT_THROW(iter->move_next(), std::logic_error);
}

// find отдаёт хранимый элемент, а не копию
TEST(BinarySearchTree, FindReturnsStoredElement) {
    BinarySearchTree<int> tree;
    tree.insert(2);
    tree.insert(1);
    EXPECT_EQ(&tree.find(2), &tree.find(2));
    EXPECT_EQ(tree.find(1), 1);
    EXPECT_THROW(tree.find(5), std::out_of_range);
}

TEST(BinarySearchTree, EnumeratorOutlivesTree) {
    UnqPtr<IEnumerator<int>> iter;
    {
        BinarySearchTree<int> tree;
        tree.insert(1);
        iter = tree.get_enumerator();
    }
    EXPECT_THROW(iter->move_next(), std::logic_error);
}

// Вставка по возрастанию - худший случай для BST без балансировки: высота стала бы n
TEST(BinarySearchTree, StaysBalanced) {
    BinarySearchTree<int> tree;
    for (int value = 0; value < 100000; value++) tree.insert(value);
    EXPECT_LE(tree.get_height(), 25); // AVL: высота < 1.45 * log2(n + 2) ≈ 24.1

    for (int value = 0; value < 100000; value += 2) tree.remove(value);
    EXPECT_EQ(tree.get_count(), 50000u);
    EXPECT_LE(tree.get_height(), 24); // ≈ 22.6 для n = 50000
}
