#include "graph/graph.h"
#include <stdexcept>
#include <string>

// ---------- Graph ----------

template <class V, class W>
void Graph<V, W>::check_vertex(size_t vertex) const {
    if (vertex >= labels.get_count()) throw std::out_of_range("No vertex with index " + std::to_string(vertex));
}

template <class V, class W>
void Graph<V, W>::check_edge(size_t from, size_t to, const W& weight) const {
    check_vertex(from);
    check_vertex(to);
    if (WeightTraits<W>::is_infinite(weight)) throw std::invalid_argument("Edge weight cannot be infinite");
}

template <class V, class W>
void Graph<V, W>::add_arc(size_t from, size_t to, const W& weight) {
    adjacency.get(from).append(Edge<W>{to, weight});
}

template <class V, class W>
bool Graph<V, W>::remove_arc(size_t from, size_t to, const W* weight) {
    MutableArraySequence<Edge<W>>& arcs = adjacency.get(from);
    for (size_t index = 0; index < arcs.get_count(); index++) {
        const Edge<W>& arc = arcs.get(index);
        if (arc.to != to || (weight != nullptr && !(arc.weight == *weight))) continue;
        arcs.set(index, arcs.get_last());
        arcs.remove_last();
        return true;
    }
    return false;
}

template <class V, class W>
size_t Graph<V, W>::add_vertex(const V& label) {
    if (index_of.contains_key(label)) throw std::invalid_argument("Vertex already exists");

    size_t vertex = labels.get_count();
    labels.append(label);
    try {
        adjacency.append(MutableArraySequence<Edge<W>>());
        index_of.add(label, vertex);
    } catch (...) {
        if (adjacency.get_count() > vertex) adjacency.remove_last();
        labels.remove_last();
        throw;
    }
    return vertex;
}

template <class V, class W>
std::optional<size_t> Graph<V, W>::find_vertex(const V& label) const {
    if (!index_of.contains_key(label)) return std::nullopt;
    return index_of.get(label);
}

template <class V, class W>
const V& Graph<V, W>::get_label(size_t vertex) const {
    check_vertex(vertex);
    return labels.get(vertex);
}

template <class V, class W>
OutgoingEdges<W> Graph<V, W>::outgoing_edges(size_t vertex) const {
    check_vertex(vertex);
    return OutgoingEdges<W>(adjacency.get(vertex));
}

// ---------- DirectedGraph ----------

template <class V, class W>
void DirectedGraph<V, W>::add_edge(size_t from, size_t to, const W& weight) {
    this->check_edge(from, to, weight);
    this->add_arc(from, to, weight);
    this->edge_count++;
}

template <class V, class W>
bool DirectedGraph<V, W>::remove_edge(size_t from, size_t to) {
    this->check_vertex(from);
    this->check_vertex(to);
    if (!this->remove_arc(from, to, nullptr)) return false;
    this->edge_count--;
    return true;
}

// ---------- UndirectedGraph ----------

template <class V, class W>
void UndirectedGraph<V, W>::add_edge(size_t from, size_t to, const W& weight) {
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

template <class V, class W>
bool UndirectedGraph<V, W>::remove_edge(size_t from, size_t to) {
    this->check_vertex(from);
    this->check_vertex(to);
    const MutableArraySequence<Edge<W>>& arcs = this->adjacency.get(from);
    for (size_t index = 0; index < arcs.get_count(); index++) {
        if (arcs.get(index).to != to) continue;
        W weight = arcs.get(index).weight; // Встречная дуга того же ребра - с тем же весом
        this->remove_arc(from, to, &weight);
        if (from != to) this->remove_arc(to, from, &weight);
        this->edge_count--;
        return true;
    }
    return false;
}
