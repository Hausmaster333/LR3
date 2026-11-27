#ifndef PARTIAL_ORDER_H
#define PARTIAL_ORDER_H

#include "graph/bit_matrix.h"
#include "graph/graph.h"
#include <functional>
#include <optional>

struct OrderViolation {
    enum Kind { NotReflexive, NotAntisymmetric, NotTransitive };

    Kind kind;
    size_t first; // !(a ≤ a) / a ≤ b и b ≤ a / a ≤ b
    size_t second; // - / - / b ≤ c
    size_t third; // - / - / но не a ≤ c
};

template <class T>
class PartialOrder {
    private:
        MutableArraySequence<T> elements;
        std::function<bool(const T&, const T&)> less_equal;
    public:
        PartialOrder(const MutableArraySequence<T>& elements, std::function<bool(const T&, const T&)> less_equal);

        size_t get_count() const { return elements.get_count(); }
        const T& get(size_t index) const { return elements.get(index); }
        bool compare(size_t first, size_t second) const { return less_equal(elements.get(first), elements.get(second)); }

        std::optional<OrderViolation> find_violation() const;

        DirectedGraph<int> to_graph() const;
};

#include "graph/partial_order.tpp"

#endif
