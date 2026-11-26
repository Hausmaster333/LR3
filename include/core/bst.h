#ifndef BINARY_SEARCH_TREE_H
#define BINARY_SEARCH_TREE_H

#include "core/dynamic_array.h"
#include "core/ienumerator.h"
#include <cstddef>
#include <stdexcept>
#include <utility>

// AVL-дерево из ЛР-1/ЛР-2, оставлено только то, что нужно словарю: вставка, удаление,
// поиск и обход по возрастанию. Порядок задаёт operator< типа T, повторов нет.
// Узлами владеют ShrdPtr родителей, сырых указателей на узлы нет.
template <class T>
class BinarySearchTree : public IEnumerable<T> {
    private:
        struct Node;
        using NodePtr = ShrdPtr<Node>;

        struct Node {
            T value;
            NodePtr left;
            NodePtr right;
            int height;

            explicit Node(const T& value) : value(value), height(1) {}
        };

        // Обход по возрастанию со своим стеком не глубже высоты дерева. Стек держит узлы
        // через ShrdPtr, поэтому удалённый узел не прочитать даже в обход проверки версии.
        class Enumerator : public IEnumerator<T> {
            private:
                DynamicArray<NodePtr> stack;
                size_t depth;
                NodePtr root;
                NodePtr current;
                ShrdPtr<IteratorState> state;
                size_t expected_version;

                void check_owner() const;
                void push_left(const NodePtr& node);
            public:
                Enumerator(const NodePtr& root, int height, ShrdPtr<IteratorState> state);

                bool move_next() override;
                const T& get_current() const override;
                void reset() override;
        };

        NodePtr root;
        size_t count;
        ShrdPtr<IteratorState> state;

        static int height_of(const NodePtr& node) { return node ? node->height : 0; }
        static void update(const NodePtr& node);
        static void rotate_left(NodePtr& node);
        static void rotate_right(NodePtr& node);
        static void rebalance(NodePtr& node);
        static bool insert_into(NodePtr& node, const T& value);
        static bool remove_from(NodePtr& node, const T& value);
        static NodePtr detach_min(NodePtr& node);
        static NodePtr clone(const NodePtr& node);

        // Спуск по ссылкам, без копий ShrdPtr: узел со значением или пустое место, где он был бы
        static const NodePtr& find_link(const NodePtr& node, const T& value);
    public:
        BinarySearchTree();
        BinarySearchTree(const BinarySearchTree<T>& other);
        BinarySearchTree(BinarySearchTree<T>&& other);
        BinarySearchTree<T>& operator=(const BinarySearchTree<T>& other);
        BinarySearchTree<T>& operator=(BinarySearchTree<T>&& other) noexcept;
        ~BinarySearchTree() override;

        bool insert(const T& value); // false, если такой элемент уже есть
        bool remove(const T& value); // false, если элемента нет
        const T& find(const T& value) const; // Хранимый элемент; нет - std::out_of_range
        bool contains(const T& value) const { return static_cast<bool>(find_link(root, value)); }
        size_t get_count() const { return count; }
        int get_height() const { return height_of(root); }
        void swap(BinarySearchTree<T>& other) noexcept;

        // После изменения или уничтожения дерева перечислитель бросает std::logic_error
        UnqPtr<IEnumerator<T>> get_enumerator() const override;
};

#include "core/bst.tpp"

#endif
