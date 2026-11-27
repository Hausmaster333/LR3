#include "graph/graph.h"
#include <stdexcept>
#include <string>

template <class W>
void Graph<W>::check_vertex(size_t vertex) const {
    if (vertex >= adjacency.get_count()) throw std::out_of_range("No vertex with index " + std::to_string(vertex));
}

template <class W>
void Graph<W>::check_edge(size_t from, size_t to, const W& weight) const {
    check_vertex(from);
    check_vertex(to);
    if (WeightTraits<W>::is_infinite(weight)) throw std::invalid_argument("Edge weight cannot be infinite");
}

template <class W>
void Graph<W>::add_arc(size_t from, size_t to, const W& weight) {
    adjacency.get(from).append(Edge{to, weight});
}

template <class W>
bool Graph<W>::remove_arc(size_t from, size_t to, const W* weight) {
    MutableArraySequence<Edge>& arcs = adjacency.get(from);
    for (size_t index = 0; index < arcs.get_count(); index++) {
        const Edge& arc = arcs.get(index);
        if (arc.to != to || (weight != nullptr && !(arc.weight == *weight))) continue;
        arcs.set(index, arcs.get_last());
        arcs.remove_last();
        return true;
    }
    return false;
}

template <class W>
size_t Graph<W>::add_vertex() {
    size_t vertex = adjacency.get_count();
    adjacency.append(MutableArraySequence<Edge>());
    return vertex;
}

template <class W>
typename Graph<W>::EdgeRange Graph<W>::edges_from(size_t vertex) const {
    check_vertex(vertex);
    return EdgeRange(adjacency.get(vertex));
}

template <class W>
void DirectedGraph<W>::add_edge(size_t from, size_t to, const W& weight) {
    this->check_edge(from, to, weight);
    this->add_arc(from, to, weight);
    this->edge_count++;
}

template <class W>
bool DirectedGraph<W>::remove_edge(size_t from, size_t to) {
    this->check_vertex(from);
    this->check_vertex(to);
    if (!this->remove_arc(from, to, nullptr)) return false;
    this->edge_count--;
    return true;
}

template <class W>
void UndirectedGraph<W>::add_edge(size_t from, size_t to, const W& weight) {
    this->check_edge(from, to, weight);
    this->add_arc(from, to, weight);
    if (from != to) {
        try {
            this->add_arc(to, from, weight);
        } catch (...) {
            this->remove_arc(from, to, &weight);
            throw;
        }
    }
    this->edge_count++;
}

template <class W>
bool UndirectedGraph<W>::remove_edge(size_t from, size_t to) {
    this->check_vertex(from);
    this->check_vertex(to);
    const auto& arcs = this->adjacency.get(from);
    for (size_t index = 0; index < arcs.get_count(); index++) {
        if (arcs.get(index).to != to) continue;
        W weight = arcs.get(index).weight;
        this->remove_arc(from, to, &weight);
        if (from != to) this->remove_arc(to, from, &weight);
        this->edge_count--;
        return true;
    }
    return false;
}
