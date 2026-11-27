#ifndef METRO_H
#define METRO_H

#include "algo/hasse.h"
#include "algo/shortest_paths.h"

struct MetroArea {
    HasseDiagram diagram;
    MutableArraySequence<size_t> stations;
    DynamicArray<std::optional<size_t>> position;
};

template <class W>
MetroArea metro_order(const Graph<W>& graph, const PathResult<W>& paths, W limit) {
    MetroArea area;
    area.position.resize(graph.get_vertex_count());
    DirectedGraph<int> relation;
    for (size_t v = 0; v < graph.get_vertex_count(); ++v) {
        if (paths.is_reachable(v) && paths.distance.get(v) <= limit) {
            area.position.get(v) = relation.add_vertex();
            area.stations.append(v);
        }
    }
    for (size_t v = 0; v < graph.get_vertex_count(); ++v) {
        auto from = area.position.get(v);
        for (const auto& edge : graph.edges_from(v)) {
            if (!(edge.weight > W{})) throw std::invalid_argument("Время перегона должно быть положительным");
            if (!from) continue;
            auto to = area.position.get(edge.to);
            if (to && paths.distance.get(v) < paths.distance.get(edge.to)
                   && WeightTraits<W>::add(paths.distance.get(v), edge.weight) == paths.distance.get(edge.to))
                relation.add_edge(*from, *to, 1);
        }
    }
    area.diagram = hasse_dfs(relation);
    return area;
}

#endif
