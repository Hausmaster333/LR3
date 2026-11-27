#ifndef VERTEX_LABELS_H
#define VERTEX_LABELS_H

#include "graph/graph.h"
#include "core/tree_dictionary.h"
#include <optional>
#include <string>

template <class Label>
class VertexLabels {
    private:
        MutableArraySequence<Label> labels;
        TreeDictionary<Label, size_t> index_of;
    public:
        const Label& get(size_t vertex) const { return labels.get(vertex); }
        std::optional<size_t> find(const Label& label) const {
            if (!index_of.contains_key(label)) return std::nullopt;
            return index_of.get(label);
        }

        void add(const Label& label) {
            size_t vertex = labels.get_count();
            labels.append(label);
            try {
                index_of.add(label, vertex);
            } catch (...) {
                labels.remove_last();
                throw;
            }
        }

        template <class W>
        size_t add_vertex(Graph<W>& graph, const Label& label) {
            if (size() != graph.get_vertex_count()) throw std::invalid_argument("Missing vertex labels");
            add(label);
            try {
                return graph.add_vertex();
            } catch (...) {
                index_of.remove(label);
                labels.remove_last();
                throw;
            }
        }

        size_t size() const { return labels.get_count(); }
};

inline VertexLabels<std::string> numbered_labels(size_t count) {
    VertexLabels<std::string> labels;
    for (size_t v = 0; v < count; ++v)
        labels.add(std::to_string(v));
    return labels;
}

#endif
