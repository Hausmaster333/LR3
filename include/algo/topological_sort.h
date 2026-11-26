#ifndef TOPOLOGICAL_SORT_H
#define TOPOLOGICAL_SORT_H

#include "algo/trace.h"
#include "graph/graph.h"
#include "queue/priority_queue.h"

// Порядок, в котором каждая дуга ведёт вперёд, или цикл, из-за которого такого порядка нет
struct TopoResult {
    MutableArraySequence<size_t> order;
    MutableArraySequence<size_t> cycle; // Вершины цикла по ходу дуг; петля - цикл из одной вершины

    bool has_cycle() const { return cycle.get_count() > 0; }
};

// Обход в глубину без рекурсии: стек свой, поэтому цепочка из миллиона вершин не переполнит
// стек вызовов. Пишет вершины в порядке выхода (postorder); на обратной дуге останавливается
// и возвращает цикл. skip_loops - не считать петли циклами (для отношения a ≤ a). O(V + E).
template <class V, class W, class K>
MutableArraySequence<size_t> depth_first_search(const DirectedGraph<V, W>& graph,
                                                MutableArraySequence<size_t>* postorder,
                                                Trace<K>* trace = nullptr, bool skip_loops = false);

template <class V, class W>
MutableArraySequence<size_t> find_cycle(const DirectedGraph<V, W>& graph);

// Порядок - развёрнутый postorder обхода в глубину. O(V + E).
template <class V, class W>
TopoResult topological_sort_dfs(const DirectedGraph<V, W>& graph, Trace<V>* trace = nullptr);

// Кан: вершины без входящих дуг по очереди уходят в ответ. Очередь с приоритетом по метке
// даёт лексикографически наименьший порядок из всех допустимых. O((V + E) log V).
template <class V, class W>
TopoResult topological_sort_kahn(const DirectedGraph<V, W>& graph, Trace<V>* trace = nullptr);

#include "algo/topological_sort.tpp"

#endif
