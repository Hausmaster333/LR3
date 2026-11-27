#ifndef BINARY_SEARCH_TREE_H
#define BINARY_SEARCH_TREE_H

#include "core/dynamic_array.h"
#include "core/ienumerator.h"
#include "core/key_value.h"
#include "ptr/weak_ptr.h"
#include <type_traits>
#include <cstddef>
#include <stdexcept>
#include <utility>

template <class K, class V>
using TreeEntry = std::conditional_t<std::is_void_v<V>, K, KeyValue<K, V>>;

template <class K, class V = void>
class BinarySearchTree : public IEnumerable<TreeEntry<K, V>> {
    private:
        using Entry = TreeEntry<K, V>;

        struct Node {
            Entry value;
            ShrdPtr<Node> left;
            ShrdPtr<Node> right;
            int height;

            explicit Node(Entry value) : value(std::move(value)), height(1) {}
        };

        using NodePtr = ShrdPtr<Node>;
        struct Generation {};

        class Enumerator : public IEnumerator<Entry> {
            private:
                DynamicArray<NodePtr> stack;
                size_t depth;
                NodePtr root;
                NodePtr current;
                WeakPtr<Generation> generation;

                void check_owner() const;
                void push_left(const NodePtr& node);
            public:
                Enumerator(const NodePtr& root, int height, const WeakPtr<Generation>& generation);

                bool move_next() override;
                const Entry& get_current() const override;
                void reset() override;
        };

        NodePtr root;
        size_t count = 0;
        mutable ShrdPtr<Generation> generation;

        static const K& key_of(const Entry& entry);
        static int height_of(const NodePtr& node) { return node ? node->height : 0; }
        static void update(const NodePtr& node);
        static void rotate_left(NodePtr& node);
        static void rotate_right(NodePtr& node);
        static void rebalance(NodePtr& node);
        static bool insert_into(NodePtr& node, Entry& value);
        static bool remove_from(NodePtr& node, const K& key);
        static NodePtr clone(const NodePtr& node);

        static const NodePtr& find_link(const NodePtr& node, const K& key);
        const NodePtr& node_at(const K& key) const;
    public:
        BinarySearchTree() = default;
        BinarySearchTree(const BinarySearchTree& other);
        BinarySearchTree(BinarySearchTree&& other) noexcept;
        BinarySearchTree& operator=(const BinarySearchTree& other);
        BinarySearchTree& operator=(BinarySearchTree&& other) noexcept;

        bool insert(Entry value);
        bool remove(const K& key);
        const Entry& find(const K& key) const;
        auto& find_value(const K& key);
        bool contains_key(const K& key) const { return bool(find_link(root, key)); }
        bool contains(const Entry& value) const { return contains_key(key_of(value)); }
        size_t get_count() const { return count; }
        int get_height() const { return height_of(root); }
        void swap(BinarySearchTree& other) noexcept;

        UnqPtr<IEnumerator<Entry>> get_enumerator() const override;
};

#include "core/bst.tpp"

#endif
