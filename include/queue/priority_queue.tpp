#include "queue/priority_queue.h"
#include <stdexcept>

template <class T, class K>
PriorityQueue<T, K>::PriorityQueue(size_t arity) : arity(arity) {
    if (arity < 2) throw std::invalid_argument("Heap arity must be >= 2");
}

template <class T, class K>
std::optional<T> PriorityQueue<T, K>::try_get_first() const {
    if (is_empty()) return std::nullopt;
    return get_first();
}

template <class T, class K>
std::optional<T> PriorityQueue<T, K>::try_get_last() const {
    if (is_empty()) return std::nullopt;
    return get_last();
}

// Родитель элемента index - (index - 1) / arity, дети - arity * index + 1 ... + arity
template <class T, class K>
void PriorityQueue<T, K>::sift_up(size_t index) {
    Entry moving = heap.get(index);
    while (index > 0) {
        size_t parent = (index - 1) / arity;
        if (!(moving.priority < heap.get(parent).priority)) break;
        heap.set(index, heap.get(parent));
        index = parent;
    }
    heap.set(index, moving);
}

template <class T, class K>
void PriorityQueue<T, K>::sift_down(size_t index) {
    size_t count = heap.get_count();
    Entry moving = heap.get(index);
    while (true) {
        size_t first_child = arity * index + 1;
        if (first_child >= count) break;

        size_t best = first_child;
        size_t last_child = first_child + arity < count ? first_child + arity : count;
        for (size_t child = first_child + 1; child < last_child; child++) {
            if (heap.get(child).priority < heap.get(best).priority) best = child;
        }
        if (!(heap.get(best).priority < moving.priority)) break;

        heap.set(index, heap.get(best));
        index = best;
    }
    heap.set(index, moving);
}

template <class T, class K>
void PriorityQueue<T, K>::enqueue(const T& item, const K& priority) {
    heap.append(Entry{item, priority});
    sift_up(heap.get_count() - 1);
}

template <class T, class K>
T PriorityQueue<T, K>::dequeue() {
    if (is_empty()) throw std::out_of_range("Priority queue is empty");

    T first = heap.get_first().item;
    heap.set(0, heap.get_last());
    heap.remove_last();
    if (!is_empty()) sift_down(0);
    return first;
}
