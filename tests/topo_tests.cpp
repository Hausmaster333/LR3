#include "app/step_history.h"
#include "app/algorithms_hub.h"
#include "gen/graph_generator.h"
#include "graph/graph_text.h"
#include <gtest/gtest.h>
#include <string>
#include <vector>

namespace {
    DirectedGraph<int> parse(const std::string& text, VertexLabels<std::string>& names) {
        DirectedGraph<int> graph;
        parse_graph<int>(text, graph, names);
        return graph;
    }

    std::vector<std::string> labels(const VertexLabels<std::string>& names,
                                    const MutableArraySequence<size_t>& vertices) {
        std::vector<std::string> result;
        for (size_t index = 0; index < vertices.get_count(); index++) result.push_back(names.get(vertices.get(index)));
        return result;
    }

    bool has_arc(const DirectedGraph<int>& graph, size_t from, size_t to) {
        for (const auto& arc : graph.edges_from(from)) {
            if (arc.to == to) return true;
        }
        return false;
    }

    // Все вершины по разу, и каждая дуга ведёт вперёд по порядку
    template <class W>
    void expect_topological(const DirectedGraph<W>& graph, const MutableArraySequence<size_t>& order) {
        ASSERT_EQ(order.get_count(), graph.get_vertex_count());
        const size_t unseen = static_cast<size_t>(-1);
        std::vector<size_t> position(graph.get_vertex_count(), unseen);
        for (size_t index = 0; index < order.get_count(); index++) {
            ASSERT_EQ(position[order.get(index)], unseen) << "vertex twice";
            position[order.get(index)] = index;
        }
        for (size_t vertex = 0; vertex < graph.get_vertex_count(); vertex++) {
            for (const auto& arc : graph.edges_from(vertex)) {
                EXPECT_LT(position[vertex], position[arc.to]);
            }
        }
    }

    // Цикл замкнут, и каждая его дуга есть в графе
    void expect_cycle(const DirectedGraph<int>& graph, const MutableArraySequence<size_t>& cycle) {
        ASSERT_GT(cycle.get_count(), 0u);
        for (size_t index = 0; index < cycle.get_count(); index++) {
            size_t from = cycle.get(index);
            size_t to = cycle.get((index + 1) % cycle.get_count());
            EXPECT_TRUE(has_arc(graph, from, to)) << "no arc " << from << " -> " << to;
        }
    }
}

// Одевание: рубашка до галстука, брюки до ремня и т.д. Кан с очередью по меткам
// из всех допустимых порядков выдаёт лексикографически наименьший
TEST(TopologicalSort, KahnIsLexicographicallySmallest) {
    VertexLabels<std::string> names;
    auto graph = parse("shirt tie\ntie jacket\ntrousers shoes\ntrousers belt\nbelt jacket\nsocks shoes\nwatch\n", names);
    TopoResult result = topological_sort_kahn<std::string>(graph, [&](size_t v) { return names.get(v); });
    EXPECT_EQ(labels(names, result.order),
              (std::vector<std::string>{"shirt", "socks", "tie", "trousers", "belt", "jacket", "shoes", "watch"}));
}

TEST(TopologicalSort, BothAlgorithmsGiveValidOrders) {
    for (unsigned seed = 1; seed <= 5; seed++) {
        GeneratorParams params;
        params.topology = topologies::dag;
        params.vertex_count = 500;
        params.average_degree = 3;
        params.seed = seed;
        DirectedGraph<int> graph;
        generate(graph, params);
        for (const auto& algorithm : algorithms_hub<int, int>().topo_sorts) {
            SCOPED_TRACE(algorithm.name + std::string(", seed ") + std::to_string(seed));
            TopoResult result = algorithm.run(graph, [](size_t v) { return static_cast<int>(v); }, nullptr);
            EXPECT_FALSE(result.has_cycle());
            expect_topological(graph, result.order);
        }
    }
}

// Цикл b - c - d - b; порядка нет, вместо него - сам цикл
TEST(TopologicalSort, CycleIsReported) {
    VertexLabels<std::string> names;
    auto graph = parse("a b\nb c\nc d\nd b\nd e\n", names);
    for (const auto& algorithm : algorithms_hub<std::string, int>().topo_sorts) {
        SCOPED_TRACE(algorithm.name);
        TopoResult result = algorithm.run(graph, [&](size_t v) { return names.get(v); }, nullptr);
        EXPECT_EQ(result.order.get_count(), 0u);
        expect_cycle(graph, result.cycle);
        EXPECT_EQ(result.cycle.get_count(), 3u);
    }
}

TEST(TopologicalSort, SelfLoopIsCycle) {
    VertexLabels<std::string> names;
    auto graph = parse("a b\nb b\n", names);
    EXPECT_EQ(labels(names, topological_sort_dfs(graph).cycle), (std::vector<std::string>{"b"}));
    EXPECT_TRUE(topological_sort_kahn(graph).has_cycle());
}

TEST(TopologicalSort, EmptyGraph) {
    DirectedGraph<int> graph;
    EXPECT_EQ(topological_sort_kahn(graph).order.get_count(), 0u);
    EXPECT_FALSE(topological_sort_dfs(graph).has_cycle());
}

// Обход без рекурсии: длинная цепочка не переполняет стек вызовов
TEST(TopologicalSort, LongChainDoesNotOverflowStack) {
    DirectedGraph<int> graph;
    const int length = 300000;
    for (int vertex = 0; vertex < length; vertex++) graph.add_vertex();
    for (int vertex = length - 1; vertex > 0; vertex--) graph.add_edge(vertex - 1, vertex, 1);
    TopoResult result = topological_sort_dfs(graph);
    ASSERT_EQ(result.order.get_count(), static_cast<size_t>(length));
    EXPECT_EQ(result.order.get(0), 0u);
    EXPECT_EQ(result.order.get(length - 1), static_cast<size_t>(length - 1));
}

TEST(TopologicalSort, DfsResumesAtSecondOutgoingEdge) {
    VertexLabels<std::string> names;
    auto graph = parse("a b\na c\nc a\n", names);
    auto result = topological_sort_dfs(graph);
    ASSERT_EQ(result.cycle.get_count(), 2u);
    expect_cycle(graph, result.cycle);
}

TEST(TopologicalSort, TraceDistinguishesOutputFromDfsExit) {
    VertexLabels<std::string> names;
    auto graph = parse("a b\n", names);
    StepHistory<std::string> kahn, dfs;
    topological_sort_kahn<std::string>(graph, [&](size_t v) { return names.get(v); }, append_steps_to(kahn));
    topological_sort_dfs(graph, append_steps_to(dfs));

    auto vertices = [&](const StepHistory<std::string>& trace, StepKind kind) {
        std::vector<std::string> result;
        for (size_t i = 0; i < trace.get_count(); ++i) {
            const auto& step = trace.get(i);
            if (step.kind == kind) result.push_back(names.get(step.vertex));
        }
        return result;
    };
    EXPECT_EQ(vertices(kahn, StepKind::AppendToOrder), (std::vector<std::string>{"a", "b"}));
    EXPECT_EQ(vertices(dfs, StepKind::Done), (std::vector<std::string>{"b", "a"}));
    EXPECT_TRUE(vertices(dfs, StepKind::AppendToOrder).empty());
}
