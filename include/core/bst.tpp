#include "core/bst.h"
#include <stdexcept>
#include <utility>

template <class K, class V>
BinarySearchTree<K, V>::Enumerator::Enumerator(const NodePtr& root, int height, const WeakPtr<Generation>& generation)
    : stack(static_cast<size_t>(height) + 1), depth(0), root(root), generation(generation) {
    push_left(root);
}

template <class K, class V>
void BinarySearchTree<K, V>::Enumerator::check_owner() const {
    if (generation.expired()) {
        throw std::logic_error("Tree was modified or destroyed during enumeration");
    }
}

template <class K, class V>
void BinarySearchTree<K, V>::Enumerator::push_left(const NodePtr& node) {
    if (!node) return;
    stack.set(depth++, node);
    push_left(node->left);
}

template <class K, class V>
bool BinarySearchTree<K, V>::Enumerator::move_next() {
    check_owner();
    if (depth == 0) {
        current.reset();
        return false;
    }
    current = std::move(stack.get(--depth));
    push_left(current->right);
    return true;
}

template <class K, class V>
const TreeEntry<K, V>& BinarySearchTree<K, V>::Enumerator::get_current() const {
    check_owner();
    if (!current) throw std::logic_error("Enumerator has no current element");
    return current->value;
}

template <class K, class V>
void BinarySearchTree<K, V>::Enumerator::reset() {
    check_owner();
    while (depth > 0) stack.get(--depth).reset();
    current.reset();
    push_left(root);
}

template <class K, class V>
BinarySearchTree<K, V>::BinarySearchTree(const BinarySearchTree& other)
    : root(clone(other.root)), count(other.count) {}

template <class K, class V>
BinarySearchTree<K, V>::BinarySearchTree(BinarySearchTree&& other) noexcept {
    swap(other);
}

template <class K, class V>
BinarySearchTree<K, V>& BinarySearchTree<K, V>::operator=(const BinarySearchTree<K, V>& other) {
    if (this == &other) return *this;

    BinarySearchTree<K, V> copy(other);
    swap(copy);
    return *this;
}

template <class K, class V>
BinarySearchTree<K, V>& BinarySearchTree<K, V>::operator=(BinarySearchTree<K, V>&& other) noexcept {
    if (this == &other) return *this;

    swap(other);
    other.root.reset();
    other.count = 0;
    return *this;
}

template <class K, class V>
void BinarySearchTree<K, V>::swap(BinarySearchTree<K, V>& other) noexcept {
    root.swap(other.root);
    std::swap(count, other.count);
    generation.reset();
    other.generation.reset();
}

template <class K, class V>
const K& BinarySearchTree<K, V>::key_of(const Entry& entry) {
    if constexpr (std::is_void_v<V>) {
        return entry;
    } else {
        return entry.key;
    }
}

template <class K, class V>
void BinarySearchTree<K, V>::update(const NodePtr& node) {
    int left_height = height_of(node->left);
    int right_height = height_of(node->right);
    node->height = 1 + (left_height > right_height ? left_height : right_height);
}

template <class K, class V>
void BinarySearchTree<K, V>::rotate_left(NodePtr& node) {
    NodePtr pivot = std::move(node->right);
    node->right = std::move(pivot->left);
    update(node);
    pivot->left = std::move(node);
    update(pivot);
    node = std::move(pivot);
}

template <class K, class V>
void BinarySearchTree<K, V>::rotate_right(NodePtr& node) {
    NodePtr pivot = std::move(node->left);
    node->left = std::move(pivot->right);
    update(node);
    pivot->right = std::move(node);
    update(pivot);
    node = std::move(pivot);
}

template <class K, class V>
void BinarySearchTree<K, V>::rebalance(NodePtr& node) {
    update(node);
    int balance = height_of(node->left) - height_of(node->right);

    if (balance > 1) {
        const NodePtr& left = node->left;
        if (height_of(left->left) < height_of(left->right)) {
            rotate_left(node->left); // Случай лево-право
        }
        rotate_right(node);
    } else if (balance < -1) {
        const NodePtr& right = node->right;
        if (height_of(right->right) < height_of(right->left)) {
            rotate_right(node->right); // Случай право-лево
        }
        rotate_left(node);
    }
}

template <class K, class V>
bool BinarySearchTree<K, V>::insert_into(NodePtr& node, Entry& value) {
    if (!node) {
        node = NodePtr::make(std::move(value));
        return true;
    }

    const K& key = key_of(value);
    bool inserted = false;
    if (key < key_of(node->value)) {
        inserted = insert_into(node->left, value);
    } else if (key_of(node->value) < key) {
        inserted = insert_into(node->right, value);
    } else {
        return false;
    }

    if (inserted) rebalance(node);
    return inserted;
}

template <class K, class V>
bool BinarySearchTree<K, V>::remove_from(NodePtr& node, const K& key) {
    if (!node) return false;

    bool removed = true;
    if (key < key_of(node->value)) {
        removed = remove_from(node->left, key);
    } else if (key_of(node->value) < key) {
        removed = remove_from(node->right, key);
    } else if (!node->left) {
        node = std::move(node->right);
    } else if (!node->right) {
        node = std::move(node->left);
    } else {
        NodePtr successor = node->right;
        while (successor->left)
            successor = successor->left;

        remove_from(node->right, key_of(successor->value));
        successor->left = std::move(node->left);
        successor->right = std::move(node->right);
        node = std::move(successor);
    }

    if (removed && node) rebalance(node);
    return removed;
}

template <class K, class V>
const typename BinarySearchTree<K, V>::NodePtr&
BinarySearchTree<K, V>::find_link(const NodePtr& node, const K& key) {
    if (!node) return node;
    if (key < key_of(node->value)) return find_link(node->left, key);
    if (key_of(node->value) < key) return find_link(node->right, key);
    return node;
}

template <class K, class V>
typename BinarySearchTree<K, V>::NodePtr BinarySearchTree<K, V>::clone(const NodePtr& node) {
    if (!node) return {};

    auto copy = NodePtr::make(node->value);
    copy->left = clone(node->left);
    copy->right = clone(node->right);
    copy->height = node->height;
    return copy;
}

template <class K, class V>
bool BinarySearchTree<K, V>::insert(Entry value) {
    bool inserted = insert_into(root, value);
    if (inserted) {
        ++count;
        generation.reset();
    }
    return inserted;
}

template <class K, class V>
bool BinarySearchTree<K, V>::remove(const K& key) {
    bool removed = remove_from(root, key);
    if (removed) {
        --count;
        generation.reset();
    }
    return removed;
}

template <class K, class V>
const typename BinarySearchTree<K, V>::NodePtr& BinarySearchTree<K, V>::node_at(const K& key) const {
    const NodePtr& node = find_link(root, key);
    if (!node) throw std::out_of_range("Key not found");
    return node;
}

template <class K, class V>
const TreeEntry<K, V>& BinarySearchTree<K, V>::find(const K& key) const {
    return node_at(key)->value;
}

template <class K, class V>
auto& BinarySearchTree<K, V>::find_value(const K& key) {
    static_assert(!std::is_void_v<V>, "A set has no mapped value");
    return node_at(key)->value.value;
}

template <class K, class V>
UnqPtr<IEnumerator<TreeEntry<K, V>>> BinarySearchTree<K, V>::get_enumerator() const {
    if (!generation) generation = ShrdPtr<Generation>::make();
    return UnqPtr<Enumerator>::make(root, get_height(), generation);
}
