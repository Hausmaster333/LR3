#ifndef PARTIAL_ORDER_H
#define PARTIAL_ORDER_H

#include "graph/bit_matrix.h"
#include "graph/graph.h"
#include <functional>
#include <optional>

// Пример нарушения аксиомы порядка на индексах элементов
struct OrderViolation {
    enum Kind { NotReflexive, NotAntisymmetric, NotTransitive };

    Kind kind;
    size_t first; // !(a ≤ a) / a ≤ b и b ≤ a / a ≤ b
    size_t second; // - / - / b ≤ c
    size_t third; // - / - / но не a ≤ c
};

// Конечное множество с отношением a ≤ b, заданным функцией. Сначала проверяется,
// что это действительно частичный порядок, потом строится граф отношения для Хассе.
template <class T>
class PartialOrder {
    private:
        MutableArraySequence<T> elements;
        std::function<bool(const T&, const T&)> less_equal;
    public:
        // Пустая функция сравнения - std::invalid_argument
        PartialOrder(const MutableArraySequence<T>& elements, std::function<bool(const T&, const T&)> less_equal);

        size_t get_count() const { return elements.get_count(); }
        const T& get(size_t index) const { return elements.get(index); }
        bool compare(size_t first, size_t second) const { return less_equal(elements.get(first), elements.get(second)); }

        // n² сравнений в матрицу, затем транзитивность строками бит: O(n³ / 64)
        std::optional<OrderViolation> find_violation() const;

        // Граф отношения: дуга a -> b для каждой пары a ≤ b, a ≠ b; label даёт подписи вершин
        template <class V>
        DirectedGraph<V, int> to_graph(V (*label)(const T&)) const;
};

#include "graph/partial_order.tpp"

#endif
