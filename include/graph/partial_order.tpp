#include "graph/partial_order.h"
#include <stdexcept>
#include <utility>

template <class T>
PartialOrder<T>::PartialOrder(const MutableArraySequence<T>& elements, std::function<bool(const T&, const T&)> less_equal)
    : elements(elements), less_equal(std::move(less_equal)) {
    if (!this->less_equal) throw std::invalid_argument("Order needs a comparison function");
}

template <class T>
std::optional<OrderViolation> PartialOrder<T>::find_violation() const {
    size_t count = get_count();
    BitMatrix relation(count);
    for (size_t first = 0; first < count; first++) {
        for (size_t second = 0; second < count; second++) {
            if (compare(first, second)) relation.set(first, second);
        }
    }

    for (size_t first = 0; first < count; first++) {
        if (!relation.get(first, first)) return OrderViolation{OrderViolation::NotReflexive, first, first, first};
    }
    for (size_t first = 0; first < count; first++) {
        for (size_t second = first + 1; second < count; second++) {
            if (relation.get(first, second) && relation.get(second, first)) {
                return OrderViolation{OrderViolation::NotAntisymmetric, first, second, second};
            }
        }
    }
    // a ≤ b требует, чтобы всё, что выше b, было выше a: строка b ⊆ строки a
    for (size_t first = 0; first < count; first++) {
        const std::uint64_t* above_first = relation.row(first);
        for (size_t second = 0; second < count; second++) {
            if (second == first || !relation.get(first, second)) continue;
            const std::uint64_t* above_second = relation.row(second);
            for (size_t word = 0; word < relation.get_words(); word++) {
                std::uint64_t missing = above_second[word] & ~above_first[word];
                if (missing != 0) {
                    size_t third = word * 64 + static_cast<size_t>(__builtin_ctzll(missing));
                    return OrderViolation{OrderViolation::NotTransitive, first, second, third};
                }
            }
        }
    }
    return std::nullopt;
}

template <class T>
template <class V>
DirectedGraph<V, int> PartialOrder<T>::to_graph(V (*label)(const T&)) const {
    DirectedGraph<V, int> graph;
    for (size_t index = 0; index < get_count(); index++) graph.add_vertex(label(elements.get(index)));
    for (size_t first = 0; first < get_count(); first++) {
        for (size_t second = 0; second < get_count(); second++) {
            if (first != second && compare(first, second)) graph.add_edge(first, second, 1);
        }
    }
    return graph;
}
