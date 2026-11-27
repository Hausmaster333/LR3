#include "algo/directed_cycle.h"

template <class W>
MutableArraySequence<size_t> find_directed_cycle(const DirectedGraph<W>& graph, bool skip_loops,
                                                 const std::function<void(size_t)>& on_finish) {
    enum : unsigned char { WHITE, GRAY, BLACK };
    using Iterator = decltype(graph.edges_from(size_t{}).begin());
    struct Frame {
        size_t vertex = 0;
        Iterator next{};
        Iterator end{};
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
        const auto edges = graph.edges_from(start);
        stack.append(Frame{start, edges.begin(), edges.end()});
        while (stack.get_count() > 0) {
            Frame& top = stack.get(stack.get_count() - 1);
            size_t vertex = top.vertex;
            if (top.next == top.end) {
                color.get(vertex) = BLACK;
                if (on_finish) on_finish(vertex);
                stack.remove_last();
                continue;
            }

            size_t next = top.next->to; // top дальше не нужен: append может переложить стек
            ++top.next;
            if (skip_loops && next == vertex) continue;
            if (color.get(next) == WHITE) {
                color.get(next) = GRAY;
                stack_position.get(next) = stack.get_count();
                const auto edges = graph.edges_from(next);
                stack.append(Frame{next, edges.begin(), edges.end()});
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
