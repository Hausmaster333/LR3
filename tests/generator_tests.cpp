#include "app/graph_topologies.h"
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
    template <class W, class F>
    void for_each_arc(const Graph<W>& graph, F visit) {
        for (size_t vertex = 0; vertex < graph.get_vertex_count(); vertex++) {
            for (const auto& arc : graph.edges_from(vertex)) visit(vertex, arc);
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
        {topologies::random, 200, 400},    // n * степень / 2 рёбер, вдвое больше дуг
        {topologies::grid, 180, 180},      // Решётка 10 x 10: 2 * 10 * 9
        {topologies::tree, 99, 99},        // n - 1
        {topologies::dag, 200, 400},
        {topologies::complete, 4950, 9900}, // n (n - 1) / 2
    };
    for (const Case& test : cases) {
        SCOPED_TRACE(test.topology.name);
        UndirectedGraph<int> undirected;
        DirectedGraph<int> directed;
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
    UndirectedGraph<int> graph;
    generate(graph, params_for(topologies::scale_free, 2000, 4));
    size_t max_degree = 0;
    for (size_t vertex = 0; vertex < graph.get_vertex_count(); vertex++) {
        max_degree = std::max(max_degree, graph.edges_from(vertex).size());
    }
    EXPECT_NEAR(static_cast<double>(graph.get_edge_count()) / 2000, 2.0, 0.1); // Рёбер ≈ n * степень / 2
    EXPECT_GT(max_degree, 40u); // У случайного графа той же плотности максимум около 12
}

TEST(Generator, DirectedAcyclicShapesHaveNoCycles) {
    for (Topology topology : {topologies::dag, topologies::grid, topologies::tree, topologies::scale_free}) {
        DirectedGraph<int> graph;
        generate(graph, params_for(topology, 500, 6));
        EXPECT_FALSE(topological_sort_dfs(graph).has_cycle()) << topology.name;
    }
}

TEST(Generator, SameSeedSameGraph) {
    GeneratorParams params = params_for(topologies::random, 50);
    params.seed = 9;
    DirectedGraph<double> first;
    DirectedGraph<double> second;
    generate(first, params);
    generate(second, params);
    EXPECT_EQ(format_graph(first, numbered_labels(first.get_vertex_count())), format_graph(second, numbered_labels(second.get_vertex_count())));
}

TEST(Generator, OtherSeedOtherGraph) {
    GeneratorParams params = params_for(topologies::random, 50);
    params.seed = 9;
    DirectedGraph<double> first;
    generate(first, params);

    params.seed = 10;
    DirectedGraph<double> other;
    generate(other, params);
    EXPECT_NE(format_graph(first, numbered_labels(first.get_vertex_count())), format_graph(other, numbered_labels(other.get_vertex_count())));
}

// Модуль веса в [2, 9], четверть дуг с минусом
TEST(Generator, WeightsInRangeAndNegativeShare) {
    GeneratorParams params = params_for(topologies::random, 1000, 10);
    params.min_weight = 2;
    params.max_weight = 9;
    params.negative_share = 0.25;
    DirectedGraph<int> graph;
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
    DirectedGraph<int> graph;
    GeneratorParams reversed_weights;
    reversed_weights.min_weight = 5;
    reversed_weights.max_weight = 1;
    EXPECT_THROW(generate(graph, reversed_weights), std::invalid_argument);

    GeneratorParams bad_share;
    bad_share.negative_share = 1.5; // Доля больше единицы
    EXPECT_THROW(generate(graph, bad_share), std::invalid_argument);

    // Полный граф на 10^5 вершин - это 5 * 10^9 рёбер
    EXPECT_THROW(generate(graph, params_for(topologies::complete, 100000)), std::invalid_argument);
}

TEST(Generator, NonEmptyGraphRejected) {
    DirectedGraph<int> graph;
    generate(graph, params_for(topologies::tree, 3));
    EXPECT_THROW(generate(graph, params_for(topologies::tree, 3)), std::invalid_argument);
}

TEST(Generator, TinyGraphs) {
    for (const auto& option : graph_topologies) {
        for (size_t count : {0, 1, 2}) {
            DirectedGraph<int> graph;
            EXPECT_NO_THROW(generate(graph, params_for(option.topology, count)));
            EXPECT_EQ(graph.get_vertex_count(), count);
        }
    }
}

TEST(Generator, CustomStarUsesTheSameWeightsAndVertices) {
    size_t center = 2;
    Topology star{"Звезда", [center](TopologyBuilder& build) {
        for (size_t v = 0; v < build.vertex_count; ++v) {
            if (v != center) build.edge(center, v);
        }
    }};
    auto params = params_for(star, 5);
    params.min_weight = params.max_weight = 7;
    DirectedGraph<int> graph;
    generate(graph, params);
    ASSERT_EQ(graph.get_vertex_count(), 5u);
    ASSERT_EQ(graph.get_edge_count(), 4u);
    ASSERT_EQ(graph.edges_from(center).size(), 4u);
    size_t expected = 0;
    for (const auto& edge : graph.edges_from(center)) {
        if (expected == center) ++expected;
        EXPECT_EQ(edge.to, expected++);
        EXPECT_EQ(edge.weight, 7);
    }
}

TEST(Generator, FailedTopologyLeavesGraphEmptyForRetry) {
    DirectedGraph<int> graph;
    auto params = params_for({"Broken", [](TopologyBuilder& build) {
        build.edge(0, 1);
        build.edge(1, build.vertex_count);
    }}, 4);
    EXPECT_THROW(generate(graph, params), std::out_of_range);
    EXPECT_EQ(graph.get_vertex_count(), 0u);
    EXPECT_EQ(graph.get_edge_count(), 0u);
    params.topology = topologies::tree;
    generate(graph, params);
    EXPECT_EQ(graph.get_edge_count(), 3u);
}
