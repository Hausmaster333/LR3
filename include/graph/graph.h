#ifndef GRAPH_H
#define GRAPH_H

#include "core/sequence.h"
#include "graph/weight_traits.h"
#include <cstddef>
#include <optional>

template <class W>
class Graph {
    public:
        using Weight = W;
        struct Edge {
            size_t to = 0;
            W weight{};
        };

        class EdgeRange {
            friend class Graph;
            const Edge* first;
            size_t count;

            explicit EdgeRange(const MutableArraySequence<Edge>& outgoing_edges)
                : first(outgoing_edges.get_count() ? &outgoing_edges.get(0) : nullptr),
                  count(outgoing_edges.get_count()) {}
        public:
            const Edge* begin() const { return first; }
            const Edge* end() const { return count ? first + count : first; }
            size_t size() const { return count; }
            bool empty() const { return count == 0; }
        };

    protected:
        MutableArraySequence<MutableArraySequence<Edge>> adjacency;
        size_t edge_count = 0;

        void check_vertex(size_t vertex) const;
        void check_edge(size_t from, size_t to, const W& weight) const;
        void add_arc(size_t from, size_t to, const W& weight);
        bool remove_arc(size_t from, size_t to, const W* weight);
    public:
        Graph() = default;
        Graph(const Graph&) = default;
        Graph(Graph&&) = default;
        Graph& operator=(const Graph&) = default;
        Graph& operator=(Graph&&) = default;
        virtual ~Graph() = default;

        size_t add_vertex();
        void clear() {
            adjacency = {};
            edge_count = 0;
        }

        EdgeRange edges_from(size_t vertex) const;

        size_t get_vertex_count() const { return adjacency.get_count(); }
        size_t get_edge_count() const { return edge_count; }

        virtual void add_edge(size_t from, size_t to, const W& weight) = 0;
        virtual bool remove_edge(size_t from, size_t to) = 0;
        virtual bool is_directed() const = 0;
};

template <class W>
class DirectedGraph : public Graph<W> {
    public:
        void add_edge(size_t from, size_t to, const W& weight) override;
        bool remove_edge(size_t from, size_t to) override;
        bool is_directed() const override { return true; }
};

template <class W>
class UndirectedGraph : public Graph<W> {
    public:
        void add_edge(size_t from, size_t to, const W& weight) override;
        bool remove_edge(size_t from, size_t to) override;
        bool is_directed() const override { return false; }
};

#include "graph/graph.tpp"

#endif
