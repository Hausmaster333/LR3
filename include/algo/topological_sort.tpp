#include "algo/topological_sort.h"

template <class V, class W, class K>
MutableArraySequence<size_t> depth_first_search(const DirectedGraph<V, W>& graph,
                                                MutableArraySequence<size_t>* postorder,
                                                Trace<K>* trace, bool skip_loops) {
    enum : unsigned char { WHITE, GRAY, BLACK };
    struct Frame {
        size_t vertex = 0;
        typename OutgoingEdges<W>::Iterator next{};
        typename OutgoingEdges<W>::Iterator end{};
    };

    size_t vertex_count = graph.get_vertex_count();
    DynamicArray<unsigned char> color(vertex_count);
    DynamicArray<size_t> stack_position(vertex_count); // Где серая вершина лежит в стеке
    MutableArraySequence<Frame> stack;
    MutableArraySequence<size_t> cycle;

    for (size_t start = 0; start < vertex_count; start++) {
        if (color.get(start) != WHITE) continue;

        color.get(start) = GRAY;
        stack_position.get(start) = 0;
        const auto edges = graph.outgoing_edges(start);
        stack.append(Frame{start, edges.begin(), edges.end()});
        record(trace, StepKind::Visit, start);
        while (stack.get_count() > 0) {
            Frame& top = stack.get(stack.get_count() - 1);
            size_t vertex = top.vertex;
            if (top.next == top.end) {
                color.get(vertex) = BLACK;
                if (postorder != nullptr) postorder->append(vertex);
                record(trace, StepKind::Done, vertex);
                stack.remove_last();
                continue;
            }

            size_t next = top.next->to; // top дальше не нужен: append может переложить стек
            ++top.next;
            if (skip_loops && next == vertex) continue;
            if (color.get(next) == WHITE) {
                color.get(next) = GRAY;
                stack_position.get(next) = stack.get_count();
                const auto edges = graph.outgoing_edges(next);
                stack.append(Frame{next, edges.begin(), edges.end()});
                record(trace, StepKind::Visit, next);
            } else if (color.get(next) == GRAY) {
                // Обратная дуга vertex -> next: цикл - часть стека от next до vertex
                for (size_t index = stack_position.get(next); index < stack.get_count(); index++) {
                    cycle.append(stack.get(index).vertex);
                }
                return cycle;
            }
        }
    }
    return cycle;
}

template <class V, class W>
MutableArraySequence<size_t> find_cycle(const DirectedGraph<V, W>& graph) {
    return depth_first_search<V, W, int>(graph, nullptr);
}

template <class V, class W>
TopoResult topological_sort_dfs(const DirectedGraph<V, W>& graph, Trace<V>* trace) {
    TopoResult result;
    MutableArraySequence<size_t> postorder;
    result.cycle = depth_first_search(graph, &postorder, trace);
    if (result.has_cycle()) return result;

    for (size_t index = postorder.get_count(); index > 0; index--) result.order.append(postorder.get(index - 1));
    return result;
}

template <class V, class W>
TopoResult topological_sort_kahn(const DirectedGraph<V, W>& graph, Trace<V>* trace) {
    size_t vertex_count = graph.get_vertex_count();
    DynamicArray<size_t> in_degree(vertex_count);
    for (size_t vertex = 0; vertex < vertex_count; vertex++) {
        for (const auto& arc : graph.outgoing_edges(vertex)) in_degree.get(arc.to)++;
    }

    PriorityQueue<size_t, V> ready;
    for (size_t vertex = 0; vertex < vertex_count; vertex++) {
        if (in_degree.get(vertex) != 0) continue;
        ready.enqueue(vertex, graph.get_label(vertex));
        record(trace, StepKind::Push, vertex, 0, graph.get_label(vertex));
    }

    TopoResult result;
    while (!ready.is_empty()) {
        V label = ready.peek_priority(0);
        size_t vertex = ready.dequeue();
        record(trace, StepKind::Pop, vertex, 0, label);
        result.order.append(vertex);
        record(trace, StepKind::Done, vertex, 0, label);

        for (const auto& arc : graph.outgoing_edges(vertex)) {
            size_t next = arc.to;
            record(trace, StepKind::Relax, vertex, next);
            if (--in_degree.get(next) != 0) continue;
            ready.enqueue(next, graph.get_label(next));
            record(trace, StepKind::Push, next, 0, graph.get_label(next));
        }
    }

    // Не все вершины вышли - остальные держит цикл
    if (result.order.get_count() < vertex_count) {
        result.order = MutableArraySequence<size_t>();
        result.cycle = find_cycle(graph);
    }
    return result;
}
