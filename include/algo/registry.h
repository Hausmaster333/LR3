#ifndef REGISTRY_H
#define REGISTRY_H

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
        const char* name;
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

    static constexpr PathAlgorithm paths[] = {
        {"Дейкстра (d = 2)", 2, [](const Graph<V, W>& graph, size_t source, Trace<W>* trace) {
            return dijkstra(graph, source, 2, trace);
        }},
        {"Дейкстра (d = 4)", 4, [](const Graph<V, W>& graph, size_t source, Trace<W>* trace) {
            return dijkstra(graph, source, 4, trace);
        }},
        {"Дейкстра (d = 8)", 8, [](const Graph<V, W>& graph, size_t source, Trace<W>* trace) {
            return dijkstra(graph, source, 8, trace);
        }},
        {"Беллман–Форд", 0, [](const Graph<V, W>& graph, size_t source, Trace<W>* trace) {
            return bellman_ford(graph, source, trace);
        }},
    };

    static constexpr TopoAlgorithm topo_sorts[] = {
        {"Кан", 2, [](const DirectedGraph<V, W>& graph, Trace<V>* trace) {
            return topological_sort_kahn(graph, trace);
        }},
        {"Обход в глубину", 0, [](const DirectedGraph<V, W>& graph, Trace<V>* trace) {
            return topological_sort_dfs(graph, trace);
        }},
    };

    static constexpr HasseAlgorithm hasse[] = {
        {"Обходы в глубину", [](const DirectedGraph<V, W>& relation, Trace<int>* trace) {
            return hasse_dfs(relation, trace);
        }},
        {"Битовые строки", [](const DirectedGraph<V, W>& relation, Trace<int>* trace) {
            return hasse_bitset(relation, trace);
        }},
    };

    static constexpr size_t path_count = sizeof(paths) / sizeof(paths[0]);
    static constexpr size_t topo_count = sizeof(topo_sorts) / sizeof(topo_sorts[0]);
    static constexpr size_t hasse_count = sizeof(hasse) / sizeof(hasse[0]);
};

#endif
