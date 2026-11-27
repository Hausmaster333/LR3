#include "algo/shortest_paths.h"
#include <stdexcept>
#include <optional>

template <class W>
MutableArraySequence<size_t> PathResult<W>::path_to(size_t target) const {
    MutableArraySequence<size_t> path;
    if (has_negative_cycle() || !is_reachable(target)) return path;

    MutableArraySequence<size_t> backwards;
    for (size_t vertex = target; vertex != source; vertex = parent.get(vertex)) backwards.append(vertex);
    path.append(source);
    for (size_t index = backwards.get_count(); index > 0; index--) path.append(backwards.get(index - 1));
    return path;
}

template <class G>
PathResult<typename G::Weight> make_path_result(const G& graph, size_t source) {
    using W = typename G::Weight;
    if (source >= graph.get_vertex_count()) throw std::out_of_range("Source vertex does not exist");

    PathResult<W> result(source);
    for (size_t vertex = 0; vertex < graph.get_vertex_count(); vertex++) {
        result.distance.append(WeightTraits<W>::infinity());
        result.parent.append(vertex);
    }
    result.distance.set(source, WeightTraits<W>::zero());
    return result;
}

template <class G>
PathResult<typename G::Weight> dijkstra(const G& graph, size_t source, size_t arity, const StepHandler<typename G::Weight>& on_step) {
    using W = typename G::Weight;
    PathResult<W> result = make_path_result(graph, source);
    size_t vertex_count = graph.get_vertex_count();
    for (size_t vertex = 0; vertex < vertex_count; vertex++) {
        for (const auto& arc : graph.edges_from(vertex)) {
            if (arc.weight < WeightTraits<W>::zero()) {
                throw std::invalid_argument("Dijkstra needs non-negative weights, use Bellman-Ford");
            }
        }
    }

    DynamicArray<bool> settled(vertex_count);
    PriorityQueue<size_t, W> queue(arity);
    queue.enqueue(source, WeightTraits<W>::zero());
    emit_step(on_step, StepKind::Push, source, 0, WeightTraits<W>::zero());

    while (!queue.is_empty()) {
        W distance = queue.peek_priority(0);
        size_t current = queue.dequeue();
        emit_step(on_step, StepKind::Pop, current, 0, distance);
        if (settled.get(current)) continue;

        settled.get(current) = true;
        emit_step(on_step, StepKind::Visit, current, 0, distance);
        for (const auto& arc : graph.edges_from(current)) {
            W candidate = WeightTraits<W>::add(distance, arc.weight);
            if (settled.get(arc.to) || !(candidate < result.distance.get(arc.to))) {
                emit_step(on_step, StepKind::Skip, current, arc.to, candidate, &arc.weight);
                continue;
            }
            result.distance.set(arc.to, candidate);
            result.parent.set(arc.to, current);
            queue.enqueue(arc.to, candidate);
            emit_step(on_step, StepKind::Relax, current, arc.to, candidate, &arc.weight);
            emit_step(on_step, StepKind::Push, arc.to, 0, candidate);
        }
    }
    emit_step(on_step, StepKind::Done, source); // Отдельный кадр для итогового маршрута
    return result;
}

template <class G>
PathResult<typename G::Weight> bellman_ford(const G& graph, size_t source, const StepHandler<typename G::Weight>& on_step) {
    using W = typename G::Weight;
    PathResult<W> result = make_path_result(graph, source);
    size_t vertex_count = graph.get_vertex_count();

    std::optional<size_t> last_relaxed;
    for (size_t round = 0; round < vertex_count; round++) {
        last_relaxed.reset();
        for (size_t vertex = 0; vertex < vertex_count; vertex++) {
            W distance = result.distance.get(vertex);
            if (WeightTraits<W>::is_infinite(distance)) continue;

            for (const auto& arc : graph.edges_from(vertex)) {
                W candidate = WeightTraits<W>::add(distance, arc.weight);
                if (!(candidate < result.distance.get(arc.to))) continue;
                result.distance.set(arc.to, candidate);
                result.parent.set(arc.to, vertex);
                last_relaxed = arc.to;
                emit_step(on_step, StepKind::Relax, vertex, arc.to, candidate);
            }
        }
        if (!last_relaxed) return result;
    }

    size_t vertex = *last_relaxed;
    for (size_t step = 0; step < vertex_count; step++)
        vertex = result.parent.get(vertex);
    MutableArraySequence<size_t> backwards;
    size_t start = vertex;
    do {
        backwards.append(vertex);
        vertex = result.parent.get(vertex);
    } while (vertex != start);
    for (size_t index = backwards.get_count(); index > 0; index--) {
        result.negative_cycle.append(backwards.get(index - 1));
    }
    return result;
}
