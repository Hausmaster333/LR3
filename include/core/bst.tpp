#include "core/bst.h"
#include <stdexcept>
#include <utility>

// ---------- Enumerator ----------

template <class T>
BinarySearchTree<T>::Enumerator::Enumerator(const NodePtr& root, int height, ShrdPtr<IteratorState> state)
    : stack(static_cast<size_t>(height) + 1), depth(0), root(root), state(std::move(state)),
      expected_version(this->state->version) {
    push_left(root);
}

template <class T>
void BinarySearchTree<T>::Enumerator::check_owner() const {
    if (!state->alive || state->version != expected_version) {
        throw std::logic_error("Tree was modified or destroyed during enumeration");
    }
}

template <class T>
void BinarySearchTree<T>::Enumerator::push_left(const NodePtr& node) {
    if (!node) return;
    stack.set(depth++, node);
    push_left(node->left);
}

template <class T>
bool BinarySearchTree<T>::Enumerator::move_next() {
    check_owner();
    if (depth == 0) {
        current.reset();
        return false;
    }
    current = std::move(stack.get(--depth));
    push_left(current->right);
    return true;
}

template <class T>
const T& BinarySearchTree<T>::Enumerator::get_current() const {
    check_owner();
    if (!current) throw std::logic_error("Enumerator has no current element");
    return current->value;
}

template <class T>
void BinarySearchTree<T>::Enumerator::reset() {
    check_owner();
    while (depth > 0) stack.get(--depth).reset();
    current.reset();
    push_left(root);
}

// ---------- BinarySearchTree ----------

template <class T>
BinarySearchTree<T>::BinarySearchTree() : count(0), state(ShrdPtr<IteratorState>::make()) {}

template <class T>
BinarySearchTree<T>::BinarySearchTree(const BinarySearchTree<T>& other)
    : IEnumerable<T>(other), root(clone(other.root)), count(other.count),
      state(ShrdPtr<IteratorState>::make()) {}

// Узлы переезжают, источник становится пустым деревом и остаётся рабочим
template <class T>
BinarySearchTree<T>::BinarySearchTree(BinarySearchTree<T>&& other) : BinarySearchTree() {
    swap(other);
}

template <class T>
BinarySearchTree<T>& BinarySearchTree<T>::operator=(const BinarySearchTree<T>& other) {
    if (this == &other) return *this;

    BinarySearchTree<T> copy(other);
    swap(copy);
    return *this;
}

template <class T>
BinarySearchTree<T>& BinarySearchTree<T>::operator=(BinarySearchTree<T>&& other) noexcept {
    if (this == &other) return *this;

    swap(other);
    other.root.reset();
    other.count = 0;
    return *this;
}

template <class T>
BinarySearchTree<T>::~BinarySearchTree() {
    state->alive = false;
}

template <class T>
void BinarySearchTree<T>::swap(BinarySearchTree<T>& other) noexcept {
    root.swap(other.root);
    std::swap(count, other.count);
    state->version++;
    other.state->version++;
}

template <class T>
void BinarySearchTree<T>::update(const NodePtr& node) {
    int left_height = height_of(node->left);
    int right_height = height_of(node->right);
    node->height = 1 + (left_height > right_height ? left_height : right_height);
}

// Левый поворот: node(A, pivot(B, C)) -> pivot(node(A, B), C)
template <class T>
void BinarySearchTree<T>::rotate_left(NodePtr& node) {
    NodePtr pivot = std::move(node->right);
    node->right = std::move(pivot->left);
    update(node);
    pivot->left = std::move(node);
    update(pivot);
    node = std::move(pivot);
}

template <class T>
void BinarySearchTree<T>::rotate_right(NodePtr& node) {
    NodePtr pivot = std::move(node->left);
    node->left = std::move(pivot->right);
    update(node);
    pivot->right = std::move(node);
    update(pivot);
    node = std::move(pivot);
}

template <class T>
void BinarySearchTree<T>::rebalance(NodePtr& node) {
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

template <class T>
bool BinarySearchTree<T>::insert_into(NodePtr& node, const T& value) {
    if (!node) {
        node = NodePtr::make(value);
        return true;
    }

    bool inserted = false;
    if (value < node->value) {
        inserted = insert_into(node->left, value);
    } else if (node->value < value) {
        inserted = insert_into(node->right, value);
    } else {
        return false;
    }

    if (inserted) rebalance(node);
    return inserted;
}

// Отцепляет минимальный узел поддерева, не копируя значения
template <class T>
typename BinarySearchTree<T>::NodePtr BinarySearchTree<T>::detach_min(NodePtr& node) {
    if (!node->left) {
        NodePtr min = std::move(node);
        node = std::move(min->right);
        return min;
    }

    NodePtr min = detach_min(node->left);
    rebalance(node);
    return min;
}

template <class T>
bool BinarySearchTree<T>::remove_from(NodePtr& node, const T& value) {
    if (!node) return false;

    bool removed = true;
    if (value < node->value) {
        removed = remove_from(node->left, value);
    } else if (node->value < value) {
        removed = remove_from(node->right, value);
    } else if (!node->left) {
        node = std::move(node->right);
    } else if (!node->right) {
        node = std::move(node->left);
    } else {
        // Два ребёнка: на место узла встаёт минимальный из правого поддерева
        NodePtr successor = detach_min(node->right);
        successor->left = std::move(node->left);
        successor->right = std::move(node->right);
        node = std::move(successor);
    }

    if (removed && node) rebalance(node);
    return removed;
}

template <class T>
typename BinarySearchTree<T>::NodePtr BinarySearchTree<T>::clone(const NodePtr& node) {
    if (!node) return {};

    auto copy = NodePtr::make(node->value);
    copy->left = clone(node->left);
    copy->right = clone(node->right);
    copy->height = node->height;
    return copy;
}

template <class T>
const typename BinarySearchTree<T>::NodePtr&
BinarySearchTree<T>::find_link(const NodePtr& node, const T& value) {
    if (!node) return node;
    if (value < node->value) return find_link(node->left, value);
    if (node->value < value) return find_link(node->right, value);
    return node;
}

template <class T>
bool BinarySearchTree<T>::insert(const T& value) {
    if (!insert_into(root, value)) return false;
    count++;
    state->version++;
    return true;
}

template <class T>
bool BinarySearchTree<T>::remove(const T& value) {
    if (!remove_from(root, value)) return false;
    count--;
    state->version++;
    return true;
}

template <class T>
const T& BinarySearchTree<T>::find(const T& value) const {
    const NodePtr& node = find_link(root, value);
    if (!node) throw std::out_of_range("Element not found");
    return node->value;
}

template <class T>
UnqPtr<IEnumerator<T>> BinarySearchTree<T>::get_enumerator() const {
    return UnqPtr<Enumerator>::make(root, get_height(), state);
}
