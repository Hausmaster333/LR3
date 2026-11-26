#include "algo/topological_sort.h"
#include "gen/graph_generator.h"
#include "graph/graph_text.h"
#include <gtest/gtest.h>
#include <algorithm>

namespace {
    GeneratorParams params_for(Topology topology, size_t count, double degree = 4) {
        GeneratorParams params;
        params.topology = topology;
        params.vertex_count = count;
        params.average_degree = degree;
        return params;
    }

    // Вызывает visit(from, arc) для каждой дуги графа
    template <class V, class W, class F>
    void for_each_arc(const Graph<V, W>& graph, F visit) {
        for (size_t vertex = 0; vertex < graph.get_vertex_count(); vertex++) {
            for (const auto& arc : graph.outgoing_edges(vertex)) visit(vertex, arc);
        }
    }
}

// 100 вершин, средняя степень 4: у каждой формы своё точное число рёбер
TEST(Generator, EdgeCountsByTopology) {
    struct Case {
        Topology topology;
        size_t undirected_edges;
        size_t directed_edges;
    };
    const Case cases[] = {
        {Topology::Random, 200, 400},    // n * степень / 2 рёбер, вдвое больше дуг
        {Topology::Grid, 180, 180},      // Решётка 10 x 10: 2 * 10 * 9
        {Topology::Tree, 99, 99},        // n - 1
        {Topology::Dag, 200, 400},
        {Topology::Complete, 4950, 9900}, // n (n - 1) / 2
    };
    for (const Case& test : cases) {
        SCOPED_TRACE(topology_name(test.topology));
        UndirectedGraph<int, int> undirected;
        DirectedGraph<int, int> directed;
        generate(undirected, params_for(test.topology, 100));
        generate(directed, params_for(test.topology, 100));
        EXPECT_EQ(undirected.get_vertex_count(), 100u);
        EXPECT_EQ(undirected.get_edge_count(), test.undirected_edges);
        EXPECT_EQ(directed.get_edge_count(), test.directed_edges);

        bool self_loop = false;
        for_each_arc(directed, [&](size_t from, const auto& arc) { self_loop = self_loop || arc.to == from; });
        EXPECT_FALSE(self_loop);
    }
}

TEST(Generator, ScaleFreeHasHubs) {
    UndirectedGraph<int, int> graph;
    generate(graph, params_for(Topology::ScaleFree, 2000, 4));
    size_t max_degree = 0;
    for (size_t vertex = 0; vertex < graph.get_vertex_count(); vertex++) {
        max_degree = std::max(max_degree, graph.outgoing_edges(vertex).size());
    }
    EXPECT_NEAR(static_cast<double>(graph.get_edge_count()) / 2000, 2.0, 0.1); // Рёбер ≈ n * степень / 2
    EXPECT_GT(max_degree, 40u); // У случайного графа той же плотности максимум около 12
}

TEST(Generator, DirectedAcyclicShapesHaveNoCycles) {
    for (Topology topology : {Topology::Dag, Topology::Grid, Topology::Tree, Topology::ScaleFree}) {
        DirectedGraph<int, int> graph;
        generate(graph, params_for(topology, 500, 6));
        EXPECT_FALSE(topological_sort_dfs(graph).has_cycle()) << topology_name(topology);
    }
}

TEST(Generator, SameSeedSameGraph) {
    GeneratorParams params = params_for(Topology::Random, 50);
    params.seed = 9;
    DirectedGraph<std::string, double> first;
    DirectedGraph<std::string, double> second;
    generate(first, params);
    generate(second, params);
    EXPECT_EQ(format_graph(first), format_graph(second));
}

TEST(Generator, OtherSeedOtherGraph) {
    GeneratorParams params = params_for(Topology::Random, 50);
    params.seed = 9;
    DirectedGraph<std::string, double> first;
    generate(first, params);

    params.seed = 10;
    DirectedGraph<std::string, double> other;
    generate(other, params);
    EXPECT_NE(format_graph(first), format_graph(other));
}

// Модуль веса в [2, 9], четверть дуг с минусом
TEST(Generator, WeightsInRangeAndNegativeShare) {
    GeneratorParams params = params_for(Topology::Random, 1000, 10);
    params.min_weight = 2;
    params.max_weight = 9;
    params.negative_share = 0.25;
    DirectedGraph<int, int> graph;
    generate(graph, params);

    size_t negative = 0;
    for_each_arc(graph, [&](size_t, const auto& arc) {
        if (arc.weight < 0) negative++;
        EXPECT_GE(std::abs(arc.weight), 2);
        EXPECT_LE(std::abs(arc.weight), 9);
    });
    EXPECT_NEAR(static_cast<double>(negative) / graph.get_edge_count(), 0.25, 0.03);
}

TEST(Generator, BadParamsRejected) {
    DirectedGraph<int, int> graph;
    GeneratorParams reversed_weights;
    reversed_weights.min_weight = 5;
    reversed_weights.max_weight = 1;
    EXPECT_THROW(generate(graph, reversed_weights), std::invalid_argument);

    GeneratorParams bad_share;
    bad_share.negative_share = 1.5; // Доля больше единицы
    EXPECT_THROW(generate(graph, bad_share), std::invalid_argument);

    // Полный граф на 10^5 вершин - это 5 * 10^9 рёбер
    EXPECT_THROW(generate(graph, params_for(Topology::Complete, 100000)), std::invalid_argument);
}

TEST(Generator, NonEmptyGraphRejected) {
    DirectedGraph<int, int> graph;
    generate(graph, params_for(Topology::Tree, 3));
    EXPECT_THROW(generate(graph, params_for(Topology::Tree, 3)), std::invalid_argument);
}

TEST(Generator, TinyGraphs) {
    for (int topology = 0; topology < TOPOLOGY_COUNT; topology++) {
        for (size_t count : {0, 1, 2}) {
            DirectedGraph<int, int> graph;
            EXPECT_NO_THROW(generate(graph, params_for(static_cast<Topology>(topology), count)));
            EXPECT_EQ(graph.get_vertex_count(), count);
        }
    }
}
