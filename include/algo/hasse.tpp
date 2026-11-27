#include "algo/hasse.h"

template <class W>
HasseDiagram hasse_start(const DirectedGraph<W>& relation) {
    HasseDiagram diagram;
    for (size_t vertex = 0; vertex < relation.get_vertex_count(); vertex++) {
        diagram.covers.add_vertex();
    }
    diagram.cycle = find_directed_cycle(relation, true);
    return diagram;
}

template <class W>
void hasse_keep_covers(const DirectedGraph<W>& relation, size_t vertex, HasseDiagram& diagram,
                       const DynamicArray<size_t>& transitive, DynamicArray<size_t>& added, size_t stamp,
                       const StepHandler<int>& on_step) {
    for (const auto& arc : relation.edges_from(vertex)) {
        size_t next = arc.to;
        if (next == vertex || added.get(next) == stamp) continue;
        if (transitive.get(next) == stamp) {
            emit_step(on_step, StepKind::Drop, vertex, next);
            continue;
        }
        added.get(next) = stamp;
        diagram.covers.add_edge(vertex, next, 1);
        emit_step(on_step, StepKind::Keep, vertex, next);
    }
}

inline void hasse_finish(HasseDiagram& diagram) {
    size_t count = diagram.covers.get_vertex_count();
    DirectedGraph<int> predecessors;
    for (size_t vertex = 0; vertex < count; vertex++) {
        predecessors.add_vertex();
        diagram.level.append(0);
    }

    for (size_t vertex = 0; vertex < count; vertex++) {
        const auto arcs = diagram.covers.edges_from(vertex);
        if (arcs.empty()) diagram.maximal.append(vertex);
        for (const auto& arc : arcs) predecessors.add_edge(arc.to, vertex, 1);
    }

    for (size_t vertex = 0; vertex < count; vertex++) {
        if (predecessors.edges_from(vertex).empty()) diagram.minimal.append(vertex);
    }
    find_directed_cycle(predecessors, false, [&](size_t vertex) {
        size_t level = 0;
        for (const auto& arc : predecessors.edges_from(vertex)) {
            size_t candidate = diagram.level.get(arc.to) + 1;
            if (candidate > level) level = candidate;
        }
        diagram.level.set(vertex, level);
    });
}

template <class W>
HasseDiagram hasse_dfs(const DirectedGraph<W>& relation, const StepHandler<int>& on_step) {
    HasseDiagram diagram = hasse_start(relation);
    if (!diagram.is_valid()) return diagram;

    size_t count = relation.get_vertex_count();
    DynamicArray<size_t> transitive(count);
    DynamicArray<size_t> added(count);
    MutableArraySequence<size_t> stack;
    for (size_t vertex = 0; vertex < count; vertex++) {
        size_t stamp = vertex + 1;
        for (const auto& arc : relation.edges_from(vertex)) {
            size_t middle = arc.to;
            if (middle != vertex) stack.append(middle);
        }

        while (stack.get_count() > 0) {
            size_t current = stack.get_last();
            stack.remove_last();
            for (const auto& arc : relation.edges_from(current)) {
                size_t next = arc.to;
                if (next == current || transitive.get(next) == stamp) continue;
                transitive.get(next) = stamp;
                stack.append(next);
            }
        }
        hasse_keep_covers(relation, vertex, diagram, transitive, added, stamp, on_step);
    }
    hasse_finish(diagram);
    return diagram;
}

template <class W>
HasseDiagram hasse_bitset(const DirectedGraph<W>& relation, const StepHandler<int>& on_step) {
    HasseDiagram diagram = hasse_start(relation);
    if (!diagram.is_valid()) return diagram;

    size_t count = relation.get_vertex_count();
    BitMatrix reach(count);
    find_directed_cycle(relation, true, [&](size_t vertex) {
        for (const auto& arc : relation.edges_from(vertex)) {
            size_t next = arc.to;
            if (next == vertex) continue;
            reach.merge_row(vertex, next);
            reach.set(vertex, next);
        }
    });

    DynamicArray<std::uint64_t> above_successors(reach.get_words()); // Объединение reach последователей
    DynamicArray<size_t> transitive(count);
    DynamicArray<size_t> added(count);
    for (size_t vertex = 0; vertex < count; vertex++) {
        size_t stamp = vertex + 1;
        std::uint64_t* row = &above_successors.get(0);
        for (size_t word = 0; word < reach.get_words(); word++) row[word] = 0;

        const auto arcs = relation.edges_from(vertex);
        for (const auto& arc : arcs) {
            size_t next = arc.to;
            if (next == vertex) continue;
            const std::uint64_t* from = reach.row(next);
            for (size_t word = 0; word < reach.get_words(); word++) row[word] |= from[word];
        }
        for (const auto& arc : arcs) {
            size_t next = arc.to;
            if ((row[next / 64] >> (next % 64)) & 1u) transitive.get(next) = stamp;
        }
        hasse_keep_covers(relation, vertex, diagram, transitive, added, stamp, on_step);
    }
    hasse_finish(diagram);
    return diagram;
}
