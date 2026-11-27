#ifndef SHORTEST_PATHS_H
#define SHORTEST_PATHS_H

#include "algo/algorithm_step.h"
#include "graph/graph.h"
#include "queue/priority_queue.h"

template <class W>
struct PathResult {
    explicit PathResult(size_t source) : source(source) {}

    size_t source;
    MutableArraySequence<W> distance;
    MutableArraySequence<size_t> parent;
    MutableArraySequence<size_t> negative_cycle;

    bool has_negative_cycle() const { return negative_cycle.get_count() > 0; }
    bool is_reachable(size_t vertex) const { return !WeightTraits<W>::is_infinite(distance.get(vertex)); }

    MutableArraySequence<size_t> path_to(size_t target) const;
};

template <class G>
PathResult<typename G::Weight> make_path_result(const G& graph, size_t source);

template <class G>
PathResult<typename G::Weight> dijkstra(const G& graph, size_t source, size_t arity = 2, const StepHandler<typename G::Weight>& on_step = {});

template <class G>
PathResult<typename G::Weight> bellman_ford(const G& graph, size_t source, const StepHandler<typename G::Weight>& on_step = {});

#include "algo/shortest_paths.tpp"

#endif
