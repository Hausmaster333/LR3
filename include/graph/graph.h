#ifndef GRAPH_H
#define GRAPH_H

#include "core/sequence.h"
#include "core/tree_dictionary.h"
#include "graph/weight_traits.h"
#include <cstddef>
#include <optional>

constexpr size_t NO_VERTEX = static_cast<size_t>(-1);

// Дуга: куда ведёт (индекс вершины) и вес
template <class W>
struct Edge {
    size_t to = 0;
    W weight = W();
};

// Диапазон действителен до изменения или уничтожения графа.
template <class W>
class OutgoingEdges {
public:
    using Iterator = const Edge<W>*;

    explicit OutgoingEdges(const MutableArraySequence<Edge<W>>& arcs)
        : count(arcs.get_count()), first(count ? &arcs.get(0) : nullptr) {}

    Iterator begin() const { return first; }
    Iterator end() const { return count ? first + count : first; }
    size_t size() const { return count; }
    bool empty() const { return count == 0; }
private:
    size_t count;
    Iterator first;
};

// Граф на списках смежности. Вершины - индексы 0..V-1 в порядке добавления, у каждой
// метка V (уникальная, нужен operator<). Алгоритмы работают только с индексами,
// метки нужны для ввода и показа. Параллельные дуги и петли разрешены.
template <class V, class W>
class Graph {
    protected:
        MutableArraySequence<V> labels;
        MutableArraySequence<MutableArraySequence<Edge<W>>> adjacency; // adjacency[v] - дуги из v
        TreeDictionary<V, size_t> index_of;
        size_t edge_count = 0;

        void check_vertex(size_t vertex) const;
        void check_edge(size_t from, size_t to, const W& weight) const;
        void add_arc(size_t from, size_t to, const W& weight);
        // Удаляет одну дугу from -> to (с этим весом, если он задан); порядок дуг не сохраняется
        bool remove_arc(size_t from, size_t to, const W* weight);
    public:
        Graph() = default;
        Graph(const Graph&) = default;
        Graph(Graph&&) = default;
        Graph& operator=(const Graph&) = default;
        Graph& operator=(Graph&&) = default;
        virtual ~Graph() = default;

        // Новая вершина в конце; метка уже занята - std::invalid_argument
        size_t add_vertex(const V& label);
        std::optional<size_t> find_vertex(const V& label) const;
        const V& get_label(size_t vertex) const;
        // Исходящие дуги; у неориентированного графа каждое ребро видно с обоих концов
        OutgoingEdges<W> outgoing_edges(size_t vertex) const;

        size_t get_vertex_count() const { return labels.get_count(); }
        size_t get_edge_count() const { return edge_count; }

        virtual void add_edge(size_t from, size_t to, const W& weight) = 0;
        virtual bool remove_edge(size_t from, size_t to) = 0; // false, если ребра нет
        virtual bool is_directed() const = 0;
};

template <class V, class W>
class DirectedGraph : public Graph<V, W> {
    public:
        void add_edge(size_t from, size_t to, const W& weight) override;
        bool remove_edge(size_t from, size_t to) override;
        bool is_directed() const override { return true; }
};

// Ребро хранится как две встречные дуги, петля - как одна
template <class V, class W>
class UndirectedGraph : public Graph<V, W> {
    public:
        void add_edge(size_t from, size_t to, const W& weight) override;
        bool remove_edge(size_t from, size_t to) override;
        bool is_directed() const override { return false; }
};

#include "graph/graph.tpp"

#endif
