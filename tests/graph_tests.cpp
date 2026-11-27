#include "graph/graph_text.h"
#include <gtest/gtest.h>
#include <string>


TEST(Graph, VerticesByLabel) {
    DirectedGraph<int> graph;
    VertexLabels<std::string> names;
    EXPECT_EQ(names.add_vertex(graph, "a"), 0u);
    EXPECT_EQ(names.add_vertex(graph, "b"), 1u);
    EXPECT_EQ(graph.get_vertex_count(), 2u);
    EXPECT_EQ(*names.find("b"), 1u);
    EXPECT_FALSE(names.find("c").has_value());
    EXPECT_EQ(names.get(1), "b");
    EXPECT_THROW(names.add_vertex(graph, "a"), std::invalid_argument);
    EXPECT_EQ(graph.get_vertex_count(), 2u);
    EXPECT_EQ(names.size(), 2u);
}

TEST(Graph, BadVertexRejected) {
    DirectedGraph<int> graph;
    graph.add_vertex();
    EXPECT_THROW(graph.edges_from(1), std::out_of_range);
    auto empty = graph.edges_from(0);
    EXPECT_EQ(empty.begin(), empty.end());
}

TEST(Graph, DirectedEdges) {
    DirectedGraph<int> graph;
    for (int vertex = 0; vertex < 3; vertex++) graph.add_vertex();
    graph.add_edge(0, 1, 5);
    graph.add_edge(0, 2, 7);
    graph.add_edge(0, 1, 9); // Параллельная дуга
    EXPECT_EQ(graph.get_edge_count(), 3u);
    EXPECT_EQ(graph.edges_from(0).size(), 3u);
    EXPECT_EQ(graph.edges_from(1).size(), 0u);

    EXPECT_TRUE(graph.remove_edge(0, 1));
    EXPECT_FALSE(graph.remove_edge(1, 0)); // Обратной дуги нет
    EXPECT_EQ(graph.get_edge_count(), 2u);
}

TEST(Graph, EdgeToMissingVertexRejected) {
    DirectedGraph<int> graph;
    for (int vertex = 0; vertex < 3; vertex++) graph.add_vertex();
    EXPECT_THROW(graph.add_edge(0, 3, 1), std::out_of_range);
    EXPECT_THROW(graph.remove_edge(5, 0), std::out_of_range);
}

TEST(Graph, UndirectedEdgeSeenFromBothEnds) {
    UndirectedGraph<int> graph;
    for (int vertex = 0; vertex < 2; vertex++) graph.add_vertex();
    graph.add_edge(0, 1, 4);
    EXPECT_EQ(graph.get_edge_count(), 1u);
    EXPECT_EQ(graph.edges_from(1).begin()->to, 0u);

    EXPECT_TRUE(graph.remove_edge(1, 0)); // Удаление с другого конца
    EXPECT_EQ(graph.edges_from(0).size(), 0u);
    EXPECT_EQ(graph.edges_from(1).size(), 0u);
}

// Петля u - u хранится одной дугой, а не двумя
TEST(Graph, UndirectedSelfLoop) {
    UndirectedGraph<int> graph;
    graph.add_vertex();
    graph.add_edge(0, 0, 1);
    EXPECT_EQ(graph.get_edge_count(), 1u);
    EXPECT_EQ(graph.edges_from(0).size(), 1u);
    EXPECT_TRUE(graph.remove_edge(0, 0));
    EXPECT_EQ(graph.get_edge_count(), 0u);
}

// Из двух параллельных рёбер с разным весом удаляются обе дуги одного ребра
TEST(Graph, UndirectedParallelEdgesStayConsistent) {
    UndirectedGraph<int> graph;
    graph.add_vertex();
    graph.add_vertex();
    graph.add_edge(0, 1, 3);
    graph.add_edge(0, 1, 8);
    graph.remove_edge(0, 1);
    ASSERT_EQ(graph.edges_from(0).size(), 1u);
    ASSERT_EQ(graph.edges_from(1).size(), 1u);
    EXPECT_EQ(graph.edges_from(0).begin()->weight, graph.edges_from(1).begin()->weight);
}

// Бесконечность означает «пути нет», дуга такого веса бессмысленна
TEST(Graph, InfiniteWeightRejected) {
    DirectedGraph<double> graph;
    graph.add_vertex();
    EXPECT_THROW(graph.add_edge(0, 0, WeightTraits<double>::infinity()), std::invalid_argument);
}

TEST(Graph, CopyIsDeep) {
    DirectedGraph<int> graph;
    graph.add_vertex();
    graph.add_vertex();
    graph.add_edge(0, 1, 1);

    DirectedGraph<int> copy = graph;
    copy.add_vertex();
    copy.add_edge(1, 2, 1);
    EXPECT_EQ(graph.get_vertex_count(), 2u);
    EXPECT_EQ(graph.get_edge_count(), 1u);
    EXPECT_EQ(copy.get_vertex_count(), 3u);
}

// Сложение не переполняется: всё, что выше бесконечности, остаётся бесконечностью
TEST(WeightTraits, IntegerAdditionSaturates) {
    using Traits = WeightTraits<int>;
    EXPECT_EQ(Traits::add(2, 3), 5);
    EXPECT_TRUE(Traits::is_infinite(Traits::add(Traits::infinity(), -100)));
    EXPECT_TRUE(Traits::is_infinite(Traits::add(Traits::infinity() - 1, 5)));
    EXPECT_EQ(Traits::add(std::numeric_limits<int>::lowest() + 1, -5), std::numeric_limits<int>::lowest());
}

TEST(WeightTraits, Parse) {
    EXPECT_EQ(WeightTraits<int>::parse("-42"), -42);
    EXPECT_DOUBLE_EQ(WeightTraits<double>::parse("2.5"), 2.5);
    EXPECT_THROW(WeightTraits<int>::parse("12x"), std::invalid_argument);
    EXPECT_THROW(WeightTraits<int>::parse(""), std::invalid_argument);
    EXPECT_THROW(WeightTraits<int>::parse("99999999999"), std::invalid_argument); // Не влезает в int
}

TEST(WeightTraits, InfinityPrintsAsInf) {
    EXPECT_EQ(WeightTraits<int>::to_string(WeightTraits<int>::infinity()), "inf");
}

// Строка "a b 5" - дуга с весом, "a b" - вес 1, одинокая метка - вершина без дуг
TEST(GraphText, ParseEdgesVerticesAndComments) {
    DirectedGraph<int> graph;
    VertexLabels<std::string> graph_names;
    parse_graph<int>("a b 5\n  b c   # вес по умолчанию\n\nd\n# комментарий\n", graph, graph_names);
    ASSERT_EQ(graph.get_vertex_count(), 4u);
    EXPECT_EQ(graph.get_edge_count(), 2u);
    EXPECT_EQ(graph.edges_from(0).begin()->weight, 5);
    EXPECT_EQ(graph.edges_from(1).begin()->weight, 1);
    EXPECT_EQ(graph_names.get(3), "d");
}

TEST(GraphText, ErrorNamesTheLine) {
    DirectedGraph<int> graph;
    VertexLabels<std::string> graph_names;
    try {
        parse_graph<int>("a b 1\na b c d\n", graph, graph_names);
        FAIL() << "expected an error";
    } catch (const std::invalid_argument& error) {
        EXPECT_EQ(std::string(error.what()).rfind("Line 2:", 0), 0u); // Сообщение начинается с номера строки
    }
}

TEST(GraphText, BadWeightRejected) {
    DirectedGraph<int> graph;
    VertexLabels<std::string> graph_names;
    EXPECT_THROW(parse_graph<int>("a b x\n", graph, graph_names), std::invalid_argument);
}

TEST(GraphText, FormatRoundTrip) {
    UndirectedGraph<double> graph;
    VertexLabels<std::string> graph_names;
    parse_graph<double>("a b 1.5\nb c 0.25\nlonely\n", graph, graph_names);
    std::string text = format_graph(graph, graph_names);

    UndirectedGraph<double> again;
    VertexLabels<std::string> again_names;
    parse_graph<double>(text, again, again_names);
    EXPECT_EQ(again.get_vertex_count(), 4u);
    EXPECT_EQ(again.get_edge_count(), 2u);
    EXPECT_EQ(format_graph(again, again_names), text);
}
