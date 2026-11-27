#ifndef TOPOLOGICAL_SORT_H
#define TOPOLOGICAL_SORT_H

#include "algo/algorithm_step.h"
#include <functional>
#include "graph/graph.h"
#include "queue/priority_queue.h"

struct TopoResult {
    MutableArraySequence<size_t> order;
    MutableArraySequence<size_t> cycle;

    bool has_cycle() const { return cycle.get_count() > 0; }
};

template <class W, class K>
MutableArraySequence<size_t> depth_first_search(const DirectedGraph<W>& graph,
                                                MutableArraySequence<size_t>* postorder,
                                                const StepHandler<K>& on_step = {}, bool skip_loops = false);

template <class W>
MutableArraySequence<size_t> find_cycle(const DirectedGraph<W>& graph);

template <class W, class V = size_t>
TopoResult topological_sort_dfs(const DirectedGraph<W>& graph, const StepHandler<V>& on_step = {});

template <class V = size_t, class W>
TopoResult topological_sort_kahn(const DirectedGraph<W>& graph,
                                 const std::function<V(size_t)>& priority = [](size_t v) { return v; },
                                 const StepHandler<V>& on_step = {});

#include "algo/topological_sort.tpp"

#endif
