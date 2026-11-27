#ifndef ALGORITHMS_HUB_H
#define ALGORITHMS_HUB_H

#include "app/registry.h"
#include "algo/hasse.h"
#include "algo/shortest_paths.h"
#include "algo/topological_sort.h"

template <class V, class W>
AlgorithmRegistry<V, W> algorithms_hub() {
    AlgorithmRegistry<V, W> algorithms;
    for (size_t arity : {2, 4, 8}) {
        algorithms.paths.add({"Дейкстра (d = " + std::to_string(arity) + ")",
                              [arity](const Graph<W>& graph, size_t source, const StepHandler<W>& on_step) {
                                  return dijkstra(graph, source, arity, on_step);
                              }, arity});
    }
    algorithms.paths.add({"Беллман–Форд", bellman_ford<Graph<W>>, 0, true});
    algorithms.topo_sorts.add({"Кан", topological_sort_kahn<V, W>, 2, true});
    algorithms.topo_sorts.add({"DFS", [](const DirectedGraph<W>& graph, const auto&, const StepHandler<V>& on_step) {
        return topological_sort_dfs(graph, on_step);
    }});
    algorithms.hasse.add({"Битовые строки", hasse_bitset<W>});
    algorithms.hasse.add({"DFS", hasse_dfs<W>});
    return algorithms;
}

#endif
