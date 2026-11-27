#include "app/step_history.h"
#include "app/graph_topologies.h"
#include "metro/map.h"
#include "metro/metro.h"
#include "app/algorithms_hub.h"
#include "gen/graph_generator.h"
#include "graph/graph_text.h"
#include <gtest/gtest.h>
#include <string>
#include <vector>

namespace {
    // 0 -1-> 1 -2-> 3, 0 -5-> 2 -1-> 3, 0 -10-> 3; вершина 4 недостижима.
    // Кратчайший путь до 3: 0 - 1 - 3 длины 3.
    DirectedGraph<int> small_graph() {
        DirectedGraph<int> graph;
        for (int vertex = 0; vertex < 5; vertex++) graph.add_vertex();
        graph.add_edge(0, 1, 1);
        graph.add_edge(1, 3, 2);
        graph.add_edge(0, 2, 5);
        graph.add_edge(2, 3, 1);
        graph.add_edge(0, 3, 10);
        return graph;
    }

    std::vector<size_t> to_vector(const MutableArraySequence<size_t>& sequence) {
        std::vector<size_t> items;
        for (size_t index = 0; index < sequence.get_count(); index++) items.push_back(sequence.get(index));
        return items;
    }

    // Самая лёгкая дуга from -> to; бесконечность, если дуги нет
    template <class W>
    W arc_weight(const Graph<W>& graph, size_t from, size_t to) {
        W best = WeightTraits<W>::infinity();
        for (const auto& arc : graph.edges_from(from)) {
            if (arc.to == to && arc.weight < best) best = arc.weight;
        }
        return best;
    }

    // Цикл замкнут, каждая его дуга есть в графе, сумма весов отрицательна
    template <class W>
    void expect_negative_cycle(const Graph<W>& graph, const MutableArraySequence<size_t>& cycle) {
        ASSERT_GT(cycle.get_count(), 0u);
        W total = WeightTraits<W>::zero();
        for (size_t index = 0; index < cycle.get_count(); index++) {
            size_t from = cycle.get(index);
            size_t to = cycle.get((index + 1) % cycle.get_count());
            W weight = arc_weight(graph, from, to);
            ASSERT_FALSE(WeightTraits<W>::is_infinite(weight)) << "no arc " << from << " -> " << to;
            total = WeightTraits<W>::add(total, weight);
        }
        EXPECT_LT(total, WeightTraits<W>::zero());
    }

    // Каждый алгоритм из реестра даёт те же расстояния, что Беллман-Форд
    void expect_same_distances(const Graph<int>& graph, const std::string& context) {
        PathResult<int> expected = bellman_ford(graph, 0);
        for (const auto& algorithm : algorithms_hub<int, int>().paths) {
            PathResult<int> result = algorithm.run(graph, 0, nullptr);
            for (size_t vertex = 0; vertex < graph.get_vertex_count(); vertex++) {
                ASSERT_EQ(result.distance.get(vertex), expected.distance.get(vertex))
                    << algorithm.name << ", " << context << ", vertex " << vertex;
            }
        }
    }
}

TEST(ShortestPaths, AllAlgorithmsOnSmallGraph) {
    DirectedGraph<int> graph = small_graph();
    for (const auto& algorithm : algorithms_hub<int, int>().paths) {
        SCOPED_TRACE(algorithm.name);
        PathResult<int> result = algorithm.run(graph, 0, nullptr);
        EXPECT_EQ(result.distance.get(3), 3);
        EXPECT_EQ(result.distance.get(2), 5);
        EXPECT_EQ(to_vector(result.path_to(3)), (std::vector<size_t>{0, 1, 3}));
        EXPECT_EQ(to_vector(result.path_to(0)), (std::vector<size_t>{0}));
        EXPECT_FALSE(result.has_negative_cycle());
    }
}

TEST(ShortestPaths, UnreachableVertexHasNoPath) {
    DirectedGraph<int> graph = small_graph();
    for (const auto& algorithm : algorithms_hub<int, int>().paths) {
        SCOPED_TRACE(algorithm.name);
        PathResult<int> result = algorithm.run(graph, 0, nullptr);
        EXPECT_FALSE(result.is_reachable(4));
        EXPECT_EQ(result.path_to(4).get_count(), 0u);
    }
}

TEST(ShortestPaths, BadSourceRejected) {
    DirectedGraph<int> graph = small_graph();
    EXPECT_THROW(dijkstra(graph, 5), std::out_of_range);
    EXPECT_THROW(bellman_ford(graph, 5), std::out_of_range);
    DirectedGraph<int> empty;
    EXPECT_THROW(dijkstra(empty, 0), std::out_of_range);
}

TEST(ShortestPaths, PathFromNonzeroSourceThroughZero) {
    DirectedGraph<int> graph;
    for (int i = 0; i < 4; ++i) graph.add_vertex();
    graph.add_edge(2, 0, 1);
    graph.add_edge(0, 1, 1);
    for (const auto& algorithm : algorithms_hub<int, int>().paths) {
        SCOPED_TRACE(algorithm.name);
        auto result = algorithm.run(graph, 2, nullptr);
        EXPECT_EQ(to_vector(result.path_to(1)), (std::vector<size_t>{2, 0, 1}));
        EXPECT_EQ(to_vector(result.path_to(2)), (std::vector<size_t>{2}));
        EXPECT_TRUE(to_vector(result.path_to(3)).empty());
    }
}

// Дейкстра на отрицательных весах молча дал бы неверный ответ, поэтому отказывается
TEST(ShortestPaths, DijkstraRejectsNegativeWeights) {
    DirectedGraph<int> graph = small_graph();
    graph.add_edge(4, 0, -1);
    EXPECT_THROW(dijkstra(graph, 0), std::invalid_argument);
}

TEST(ShortestPaths, BellmanFordNegativeWeightsWithoutCycle) {
    DirectedGraph<int> graph = small_graph();
    graph.add_edge(2, 1, -5); // 0 -> 2 -> 1 = 0, дешевле прямой дуги 0 -> 1
    PathResult<int> result = bellman_ford(graph, 0);
    EXPECT_FALSE(result.has_negative_cycle());
    EXPECT_EQ(result.distance.get(1), 0);
    EXPECT_EQ(result.distance.get(3), 2);
    EXPECT_EQ(to_vector(result.path_to(3)), (std::vector<size_t>{0, 2, 1, 3}));
}

// Через отрицательный цикл путь можно сделать сколь угодно коротким: кратчайшего нет
TEST(ShortestPaths, BellmanFordFindsNegativeCycle) {
    DirectedGraph<int> graph = small_graph();
    graph.add_edge(3, 2, -3); // 2 -> 3 -> 2 = 1 - 3 < 0
    PathResult<int> result = bellman_ford(graph, 0);
    expect_negative_cycle(graph, result.negative_cycle);
    EXPECT_EQ(result.path_to(3).get_count(), 0u);
}

TEST(ShortestPaths, NegativeSelfLoopIsCycle) {
    DirectedGraph<int> graph;
    graph.add_vertex();
    graph.add_edge(0, 0, -1);
    PathResult<int> result = bellman_ford(graph, 0);
    EXPECT_EQ(to_vector(result.negative_cycle), (std::vector<size_t>{0}));
}

// В неориентированном графе отрицательное ребро само образует цикл u - v - u
TEST(ShortestPaths, UndirectedNegativeEdgeIsCycle) {
    UndirectedGraph<int> graph;
    for (int vertex = 0; vertex < 3; vertex++) graph.add_vertex();
    graph.add_edge(0, 1, 2);
    graph.add_edge(1, 2, -1);
    PathResult<int> result = bellman_ford(graph, 0);
    expect_negative_cycle(graph, result.negative_cycle);
    EXPECT_EQ(result.negative_cycle.get_count(), 2u);
}

// Недостижимый отрицательный цикл расстояния не портит
TEST(ShortestPaths, UnreachableNegativeCycleIgnored) {
    DirectedGraph<int> graph = small_graph();
    graph.add_vertex();
    graph.add_edge(4, 5, -2);
    graph.add_edge(5, 4, -2);
    PathResult<int> result = bellman_ford(graph, 0);
    EXPECT_FALSE(result.has_negative_cycle());
    EXPECT_EQ(result.distance.get(3), 3);
}

// Все алгоритмы на случайных графах всех форм дают одни и те же расстояния
TEST(ShortestPaths, AlgorithmsAgreeOnRandomGraphs) {
    for (const auto& option : graph_topologies) {
        for (unsigned seed = 1; seed <= 3; seed++) {
            GeneratorParams params;
            params.topology = option.topology;
            params.vertex_count = 150;
            params.average_degree = 4;
            params.min_weight = 0;
            params.max_weight = 50;
            params.seed = seed;
            std::string context = std::string(params.topology.name) + ", seed " + std::to_string(seed);

            UndirectedGraph<int> undirected;
            generate(undirected, params);
            expect_same_distances(undirected, "undirected " + context);

            DirectedGraph<int> directed;
            generate(directed, params);
            expect_same_distances(directed, "directed " + context);
        }
    }
}

// Найденный путь действительно имеет найденную длину
TEST(ShortestPaths, PathLengthMatchesDistance) {
    GeneratorParams params;
    params.vertex_count = 300;
    params.average_degree = 5;
    DirectedGraph<double> graph;
    generate(graph, params);
    PathResult<double> result = dijkstra(graph, 0, 4);
    for (size_t target = 0; target < graph.get_vertex_count(); target++) {
        if (!result.is_reachable(target)) continue;
        MutableArraySequence<size_t> path = result.path_to(target);
        double length = 0;
        for (size_t step = 0; step + 1 < path.get_count(); step++) {
            length += arc_weight(graph, path.get(step), path.get(step + 1));
        }
        EXPECT_NEAR(length, result.distance.get(target), 1e-9) << "target " << target;
    }
}

// Трасса для анимации: если повторить её Push и Pop на такой же очереди,
// каждый Pop достаёт ровно ту вершину, что записана, и очередь в конце пуста
TEST(ShortestPaths, TraceReplaysQueue) {
    DirectedGraph<int> graph = small_graph();
    StepHistory<int> trace;
    dijkstra(graph, 0, 2, append_steps_to(trace));

    PriorityQueue<size_t, int> queue(2);
    size_t visits = 0;
    for (size_t index = 0; index < trace.get_count(); index++) {
        const AlgorithmStep<int>& step = trace.get(index);
        if (step.kind == StepKind::Push) queue.enqueue(step.vertex, step.priority);
        if (step.kind == StepKind::Pop) {
            EXPECT_EQ(queue.dequeue(), step.vertex);
        }
        if (step.kind == StepKind::Visit) visits++;
    }
    EXPECT_TRUE(queue.is_empty());
    EXPECT_EQ(visits, 4u); // Все достижимые вершины: 0, 1, 2, 3
}

TEST(ShortestPaths, TraceEveryCheckedArc) {
    UndirectedGraph<int> graph;
    for (int vertex = 0; vertex < 3; vertex++) graph.add_vertex();
    graph.add_edge(0, 1, 8);
    graph.add_edge(0, 2, 3);
    graph.add_edge(2, 1, 2);
    graph.add_edge(2, 1, 7); // Параллельный перегон дороже
    graph.add_edge(1, 1, 0);

    StepHistory<int> trace;
    auto result = dijkstra(graph, 0, 2, append_steps_to(trace));
    DynamicArray<int> distance(3);
    for (size_t v = 0; v < 3; v++) distance.set(v, WeightTraits<int>::infinity());
    distance.set(0, 0);
    std::vector<int> parallel_weights;
    size_t checked = 0, improved = 0;
    for (size_t i = 0; i < trace.get_count(); i++) {
        const auto& step = trace.get(i);
        if (step.kind != StepKind::Skip && step.kind != StepKind::Relax) continue;
        ASSERT_TRUE(step.edge_weight.has_value());
        if (step.vertex == 2 && step.target == 1) parallel_weights.push_back(*step.edge_weight);
        EXPECT_EQ(distance.get(step.vertex) + *step.edge_weight, step.priority);
        EXPECT_EQ(step.kind == StepKind::Relax, step.priority < distance.get(step.target));
        if (step.kind == StepKind::Relax) {
            distance.set(step.target, step.priority);
            improved++;
        }
        checked++;
    }
    EXPECT_EQ(parallel_weights, (std::vector<int>{2, 7}));
    EXPECT_EQ(checked, 9u);
    EXPECT_EQ(improved, 3u);
    EXPECT_EQ(distance.get(1), 5);
    EXPECT_EQ(result.distance.get(1), distance.get(1));
    EXPECT_EQ(trace.get_last().kind, StepKind::Done);
}

TEST(Metro, FifteenMinutesIncludesBoundaryAndReducesExpressLink) {
    UndirectedGraph<int> graph;
    for (int v = 0; v < 6; ++v) graph.add_vertex();
    graph.add_edge(0, 1, 4);
    graph.add_edge(1, 2, 11);
    graph.add_edge(0, 2, 15);
    graph.add_edge(1, 3, 5);
    graph.add_edge(2, 4, 1);
    for (const auto& algorithm : algorithms_hub<int, int>().paths) {
        auto paths = algorithm.run(graph, 0, nullptr);
        auto area = metro_order(graph, paths, 15);
        EXPECT_EQ(area.diagram.covers.get_vertex_count(), 4u);
        EXPECT_EQ(area.diagram.covers.get_edge_count(), 3u);
        EXPECT_EQ(area.diagram.minimal.get_count(), 1u);
        EXPECT_EQ(area.diagram.maximal.get_count(), 2u);
        EXPECT_FALSE(area.position.get(4));
        EXPECT_FALSE(area.position.get(5));
        EXPECT_EQ(area.diagram.covers.edges_from(0).size(), 1u);
        EXPECT_TRUE(area.diagram.covers.edges_from(2).empty());
        EXPECT_TRUE(area.diagram.covers.edges_from(3).empty());
    }
    auto isolated = metro_order(graph, dijkstra(graph, 5, 2), 15);
    EXPECT_EQ(isolated.diagram.covers.get_vertex_count(), 1u);
    EXPECT_EQ(isolated.stations.get(0), 5u);
    graph.add_edge(0, 1, 0);
    EXPECT_THROW(metro_order(graph, dijkstra(graph, 0, 2), 15), std::invalid_argument);
}

namespace {
    // Тестовое представление: -1 означает отсутствие дуги, итератор пропускает такие ячейки.
    struct MatrixGraph {
        using Weight = int;
        int cells[4][4] = {{-1, 8, 2, -1}, {-1, -1, -1, -1},
                           {-1, 3, -1, -1}, {-1, -1, -1, -1}};
        struct Arc { size_t to; int weight; };
        struct Cursor {
            const int* row;
            size_t col;
            Cursor(const int* row, size_t col) : row(row), col(col) { skip_empty(); }
            void skip_empty() { while (col < 4 && row[col] < 0) ++col; }
            Arc operator*() const { return {col, row[col]}; }
            Cursor& operator++() { ++col; skip_empty(); return *this; }
            bool operator!=(const Cursor& other) const { return col != other.col || row != other.row; }
        };
        struct Row {
            const int* cells;
            Cursor begin() const { return {cells, 0}; }
            Cursor end() const { return {cells, 4}; }
        };
        size_t get_vertex_count() const { return 4; }
        Row edges_from(size_t v) const { return {cells[v]}; }
    };
}

TEST(ShortestPaths, MatrixAndAdjacencyListUseSameAlgorithms) {
    MatrixGraph matrix;
    DirectedGraph<int> list;
    for (int i = 0; i < 4; ++i) list.add_vertex();
    list.add_edge(0, 1, 8);
    list.add_edge(0, 2, 2);
    list.add_edge(2, 1, 3);
    auto expected = dijkstra(list, 0);
    ASSERT_EQ(expected.distance.get(1), 5);
    for (const auto& result : {dijkstra(matrix, 0), bellman_ford(matrix, 0)}) {
        for (size_t i = 0; i < 4; ++i)
            EXPECT_EQ(result.distance.get(i), expected.distance.get(i));
    }
}

TEST(Metro, MoscowMapAndUserTimeLimit) {
    UndirectedGraph<int> map;
    auto names = metro::populate(map);
    ASSERT_EQ(map.get_vertex_count(), 196u);
    ASSERT_EQ(map.get_edge_count(), 233u);
    auto start = names.find("Охотный ряд · 1");
    auto transfer = names.find("Театральная · 2");
    ASSERT_TRUE(start && transfer);
    auto paths = dijkstra(map, *start);
    EXPECT_EQ(paths.distance.get(*transfer), 4);
    for (size_t i = 0; i < map.get_vertex_count(); ++i) EXPECT_TRUE(paths.is_reachable(i));
    EXPECT_EQ(metro_order(map, paths, 0).diagram.covers.get_vertex_count(), 1u);
    EXPECT_FALSE(metro_order(map, paths, 3).position.get(*transfer));
    EXPECT_TRUE(metro_order(map, paths, 4).position.get(*transfer));
}
