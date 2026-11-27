#ifndef HASSE_H
#define HASSE_H

#include "algo/algorithm_step.h"
#include "algo/directed_cycle.h"
#include "graph/bit_matrix.h"

struct HasseDiagram {
    DirectedGraph<int> covers;
    MutableArraySequence<size_t> level;
    MutableArraySequence<size_t> minimal;
    MutableArraySequence<size_t> maximal;
    MutableArraySequence<size_t> cycle;

    bool is_valid() const { return cycle.get_count() == 0; }
};

template <class W>
HasseDiagram hasse_dfs(const DirectedGraph<W>& relation, const StepHandler<int>& on_step = {});

template <class W>
HasseDiagram hasse_bitset(const DirectedGraph<W>& relation, const StepHandler<int>& on_step = {});

#include "algo/hasse.tpp"

#endif
