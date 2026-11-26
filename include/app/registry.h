#ifndef REGISTRY_H
#define REGISTRY_H

#include <string>

#include "algo/hasse.h"
#include "algo/shortest_paths.h"
#include "algo/topological_sort.h"

// Все алгоритмы по задачам. GUI строит из этих списков меню, бенчмарк сравнивает всех
// участников одной задачи на одних и тех же графах. Новый алгоритм - одна строка здесь.
// queue_arity - арность очереди с приоритетами внутри (0 - очереди нет): по ней GUI
// повторяет шаги на такой же куче и показывает её содержимое.
template <class V, class W>
struct AlgorithmRegistry {
    struct PathAlgorithm {
        std::string name;
        size_t queue_arity;
        PathResult<W> (*run)(const Graph<V, W>& graph, size_t source, Trace<W>* trace);
    };

    struct TopoAlgorithm {
        const char* name;
        size_t queue_arity;
        TopoResult (*run)(const DirectedGraph<V, W>& graph, Trace<V>* trace);
    };

    struct HasseAlgorithm {
        const char* name;
        HasseDiagram<V> (*run)(const DirectedGraph<V, W>& relation, Trace<int>* trace);
    };

    template <size_t Arity>
    static PathAlgorithm dijkstra_variant() {
        return {"Дейкстра (d = " + std::to_string(Arity) + ")", Arity,
                [](const Graph<V, W>& graph, size_t source, Trace<W>* trace) {
                    return dijkstra(graph, source, Arity, trace);
                }};
    }

    static inline const PathAlgorithm paths[] = {
        dijkstra_variant<2>(), dijkstra_variant<4>(), dijkstra_variant<8>(),
        {"Беллман–Форд", 0, bellman_ford<Graph<V, W>>},
    };

    static constexpr TopoAlgorithm topo_sorts[] = {
        {"Кан", 2, topological_sort_kahn<V, W>},
        {"Обход в глубину", 0, topological_sort_dfs<V, W>},
    };

    static constexpr HasseAlgorithm hasse[] = {
        {"Обходы в глубину", hasse_dfs<V, W>},
        {"Битовые строки", hasse_bitset<V, W>},
    };

    static constexpr size_t path_count = sizeof(paths) / sizeof(paths[0]);
    static constexpr size_t topo_count = sizeof(topo_sorts) / sizeof(topo_sorts[0]);
    static constexpr size_t hasse_count = sizeof(hasse) / sizeof(hasse[0]);
};

#endif
