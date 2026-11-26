#ifndef SHORTEST_PATHS_H
#define SHORTEST_PATHS_H

#include "algo/trace.h"
#include "graph/graph.h"
#include "queue/priority_queue.h"

// Кратчайшие пути от одной вершины до всех
template <class W>
struct PathResult {
    size_t source = NO_VERTEX;
    MutableArraySequence<W> distance; // Бесконечность - недостижима
    MutableArraySequence<size_t> parent; // Предыдущая вершина пути или NO_VERTEX
    MutableArraySequence<size_t> negative_cycle; // Вершины цикла по ходу дуг; пусто, если цикла нет

    bool has_negative_cycle() const { return negative_cycle.get_count() > 0; }
    bool is_reachable(size_t vertex) const { return !WeightTraits<W>::is_infinite(distance.get(vertex)); }

    // Вершины пути от source до target; пусто, если пути нет или расстояния не определены
    MutableArraySequence<size_t> path_to(size_t target) const;
};

// Все расстояния - бесконечность, у source - ноль; нет такой вершины - std::out_of_range
template <class G>
PathResult<typename G::Weight> make_path_result(const G& graph, size_t source);

// Дейкстра на своей d-арной куче: O((V·d + E) log_d V). Только неотрицательные веса.
// Улучшенная вершина кладётся в очередь заново, устаревшие записи пропускаются при выемке.
template <class G>
PathResult<typename G::Weight> dijkstra(const G& graph, size_t source, size_t arity = 2, Trace<typename G::Weight>* trace = nullptr);

// Беллман-Форд: O(V·E), веса любого знака. До V проходов по всем дугам, выход раньше,
// если проход ничего не улучшил. Улучшение на V-м проходе значит, что из source достижим
// отрицательный цикл; в неориентированном графе таков любое отрицательное ребро (u-v-u).
template <class G>
PathResult<typename G::Weight> bellman_ford(const G& graph, size_t source, Trace<typename G::Weight>* trace = nullptr);

#include "algo/shortest_paths.tpp"

#endif
