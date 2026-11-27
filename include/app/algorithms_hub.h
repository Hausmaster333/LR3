#ifndef ALGORITHMS_HUB_H
#define ALGORITHMS_HUB_H

#include "app/registry.h"
#include "algo/hasse.h"
#include "algo/shortest_paths.h"

template <class W>
AlgorithmRegistry<W> algorithms_hub() {
    AlgorithmRegistry<W> algorithms;
    for (size_t arity : {2, 4, 8}) {
        algorithms.paths.add({"Дейкстра (d = " + std::to_string(arity) + ")",
                              [arity](const Graph<W>& graph, size_t source, const StepHandler<W>& on_step) {
                                  return dijkstra(graph, source, arity, on_step);
                              }, arity});
    }
    algorithms.paths.add({"Беллман–Форд", bellman_ford<Graph<W>>, 0, true});
    algorithms.hasse.add({"Битовые строки", hasse_bitset<W>});
    algorithms.hasse.add({"DFS", hasse_dfs<W>});
    return algorithms;
}

#endif
