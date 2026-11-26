#ifndef METRO_H
#define METRO_H

#include "algo/hasse.h"
#include "algo/shortest_paths.h"

// Метки диаграммы — исходные номера станций; вершины вне лимита в неё не входят.
template <class V, class W>
HasseDiagram<size_t> metro_order(const Graph<V, W>& graph, const PathResult<W>& paths, W limit) {
    DirectedGraph<size_t, int> relation;
    for (size_t v = 0; v < graph.get_vertex_count(); ++v) {
        if (paths.is_reachable(v) && paths.distance.get(v) <= limit) relation.add_vertex(v);
    }
    for (size_t v = 0; v < graph.get_vertex_count(); ++v) {
        auto from = relation.find_vertex(v);
        for (const auto& edge : graph.edges_from(v)) {
            if (!(edge.weight > W{})) throw std::invalid_argument("Время перегона должно быть положительным");
            if (!from) continue;
            auto to = relation.find_vertex(edge.to);
            if (to && paths.distance.get(v) < paths.distance.get(edge.to)
                   && WeightTraits<W>::add(paths.distance.get(v), edge.weight) == paths.distance.get(edge.to))
                relation.add_edge(*from, *to, 1);
        }
    }
    return hasse_dfs(relation);
}

#endif
