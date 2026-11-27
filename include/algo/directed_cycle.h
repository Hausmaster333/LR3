#ifndef DIRECTED_CYCLE_H
#define DIRECTED_CYCLE_H

#include "graph/graph.h"
#include <functional>

template <class W>
MutableArraySequence<size_t> find_directed_cycle(const DirectedGraph<W>& graph, bool skip_loops = false,
                                                 const std::function<void(size_t)>& on_finish = {});

#include "algo/directed_cycle.tpp"

#endif
