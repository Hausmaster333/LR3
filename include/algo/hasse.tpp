#include "algo/hasse.h"

// Начало обоих алгоритмов: те же вершины без дуг и проверка, что пары не образуют цикл
template <class V, class W>
HasseDiagram<V> hasse_start(const DirectedGraph<V, W>& relation, MutableArraySequence<size_t>* postorder) {
    HasseDiagram<V> diagram;
    for (size_t vertex = 0; vertex < relation.get_vertex_count(); vertex++) {
        diagram.covers.add_vertex(relation.get_label(vertex));
    }
    diagram.cycle = depth_first_search<V, W, int>(relation, postorder, nullptr, true);
    return diagram;
}

// Дуга a -> c попадает в диаграмму, если c не достижима из a в обход (transitive[c] == stamp).
// added отсекает повторные дуги a -> c.
template <class V, class W>
void hasse_keep_covers(const DirectedGraph<V, W>& relation, size_t vertex, HasseDiagram<V>& diagram,
                       const DynamicArray<size_t>& transitive, DynamicArray<size_t>& added, size_t stamp,
                       Trace<int>* trace) {
    for (const auto& arc : relation.outgoing_edges(vertex)) {
        size_t next = arc.to;
        if (next == vertex || added.get(next) == stamp) continue;
        if (transitive.get(next) == stamp) {
            record(trace, StepKind::Drop, vertex, next);
            continue;
        }
        added.get(next) = stamp;
        diagram.covers.add_edge(vertex, next, 1);
        record(trace, StepKind::Keep, vertex, next);
    }
}

// Крайние элементы и уровни по готовой диаграмме: уровни - длиннейшие пути в порядке Кана
template <class V>
void hasse_finish(HasseDiagram<V>& diagram) {
    size_t count = diagram.covers.get_vertex_count();
    DynamicArray<size_t> in_degree(count);
    for (size_t vertex = 0; vertex < count; vertex++) {
        for (const auto& arc : diagram.covers.outgoing_edges(vertex)) in_degree.get(arc.to)++;
        diagram.level.append(0);
    }

    MutableArraySequence<size_t> ready;
    for (size_t vertex = 0; vertex < count; vertex++) {
        if (in_degree.get(vertex) == 0) {
            diagram.minimal.append(vertex);
            ready.append(vertex);
        }
        if (diagram.covers.outgoing_edges(vertex).empty()) diagram.maximal.append(vertex);
    }
    for (size_t head = 0; head < ready.get_count(); head++) {
        size_t vertex = ready.get(head);
        for (const auto& arc : diagram.covers.outgoing_edges(vertex)) {
            size_t next = arc.to;
            if (diagram.level.get(vertex) + 1 > diagram.level.get(next)) diagram.level.set(next, diagram.level.get(vertex) + 1);
            if (--in_degree.get(next) == 0) ready.append(next);
        }
    }
}

template <class V, class W>
HasseDiagram<V> hasse_dfs(const DirectedGraph<V, W>& relation, Trace<int>* trace) {
    HasseDiagram<V> diagram = hasse_start(relation, nullptr);
    if (!diagram.is_valid()) return diagram;

    size_t count = relation.get_vertex_count();
    DynamicArray<size_t> transitive(count); // Метка stamp: достижима из a путём длиной ≥ 2
    DynamicArray<size_t> added(count);
    MutableArraySequence<size_t> stack;
    for (size_t vertex = 0; vertex < count; vertex++) {
        size_t stamp = vertex + 1;
        for (const auto& arc : relation.outgoing_edges(vertex)) {
            size_t middle = arc.to;
            if (middle != vertex) stack.append(middle);
        }
        // Из стека стартуем с последователей a, сами они помечаются, только если достижимы иначе
        while (stack.get_count() > 0) {
            size_t current = stack.get_last();
            stack.remove_last();
            for (const auto& arc : relation.outgoing_edges(current)) {
                size_t next = arc.to;
                if (next == current || transitive.get(next) == stamp) continue;
                transitive.get(next) = stamp;
                stack.append(next);
            }
        }
        hasse_keep_covers(relation, vertex, diagram, transitive, added, stamp, trace);
    }
    hasse_finish(diagram);
    return diagram;
}

template <class V, class W>
HasseDiagram<V> hasse_bitset(const DirectedGraph<V, W>& relation, Trace<int>* trace) {
    MutableArraySequence<size_t> postorder;
    HasseDiagram<V> diagram = hasse_start(relation, &postorder);
    if (!diagram.is_valid()) return diagram;

    size_t count = relation.get_vertex_count();
    BitMatrix reach(count);
    for (size_t index = 0; index < postorder.get_count(); index++) {
        size_t vertex = postorder.get(index); // Все последователи уже посчитаны
        for (const auto& arc : relation.outgoing_edges(vertex)) {
            size_t next = arc.to;
            if (next == vertex) continue;
            reach.merge_row(vertex, next);
            reach.set(vertex, next);
        }
    }

    DynamicArray<std::uint64_t> above_successors(reach.get_words()); // Объединение reach последователей
    DynamicArray<size_t> transitive(count);
    DynamicArray<size_t> added(count);
    for (size_t vertex = 0; vertex < count; vertex++) {
        size_t stamp = vertex + 1;
        std::uint64_t* row = &above_successors.get(0);
        for (size_t word = 0; word < reach.get_words(); word++) row[word] = 0;

        const auto arcs = relation.outgoing_edges(vertex);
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
        hasse_keep_covers(relation, vertex, diagram, transitive, added, stamp, trace);
    }
    hasse_finish(diagram);
    return diagram;
}
