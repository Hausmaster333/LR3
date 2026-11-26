#include "graph/graph_text.h"
#include <gtest/gtest.h>
#include <chrono>
#include <string>

using std::chrono::minutes;

TEST(Graph, VerticesByLabel) {
    DirectedGraph<std::string, int> graph;
    EXPECT_EQ(graph.add_vertex("a"), 0u);
    EXPECT_EQ(graph.add_vertex("b"), 1u);
    EXPECT_EQ(graph.get_vertex_count(), 2u);
    EXPECT_EQ(*graph.find_vertex("b"), 1u);
    EXPECT_FALSE(graph.find_vertex("c").has_value());
    EXPECT_EQ(graph.get_label(1), "b");
}

TEST(Graph, BadVertexRejected) {
    DirectedGraph<std::string, int> graph;
    graph.add_vertex("a");
    EXPECT_THROW(graph.add_vertex("a"), std::invalid_argument); // Метка занята
    EXPECT_THROW(graph.get_label(1), std::out_of_range);
    EXPECT_THROW(graph.outgoing_edges(1), std::out_of_range);
    auto empty = graph.outgoing_edges(0);
    EXPECT_EQ(empty.begin(), empty.end());
}

TEST(Graph, DirectedEdges) {
    DirectedGraph<int, int> graph;
    for (int vertex = 0; vertex < 3; vertex++) graph.add_vertex(vertex);
    graph.add_edge(0, 1, 5);
    graph.add_edge(0, 2, 7);
    graph.add_edge(0, 1, 9); // Параллельная дуга
    EXPECT_EQ(graph.get_edge_count(), 3u);
    EXPECT_EQ(graph.outgoing_edges(0).size(), 3u);
    EXPECT_EQ(graph.outgoing_edges(1).size(), 0u);

    EXPECT_TRUE(graph.remove_edge(0, 1));
    EXPECT_FALSE(graph.remove_edge(1, 0)); // Обратной дуги нет
    EXPECT_EQ(graph.get_edge_count(), 2u);
}

TEST(Graph, EdgeToMissingVertexRejected) {
    DirectedGraph<int, int> graph;
    for (int vertex = 0; vertex < 3; vertex++) graph.add_vertex(vertex);
    EXPECT_THROW(graph.add_edge(0, 3, 1), std::out_of_range);
    EXPECT_THROW(graph.remove_edge(5, 0), std::out_of_range);
}

TEST(Graph, UndirectedEdgeSeenFromBothEnds) {
    UndirectedGraph<int, int> graph;
    for (int vertex = 0; vertex < 2; vertex++) graph.add_vertex(vertex);
    graph.add_edge(0, 1, 4);
    EXPECT_EQ(graph.get_edge_count(), 1u);
    EXPECT_EQ(graph.outgoing_edges(1).begin()->to, 0u);

    EXPECT_TRUE(graph.remove_edge(1, 0)); // Удаление с другого конца
    EXPECT_EQ(graph.outgoing_edges(0).size(), 0u);
    EXPECT_EQ(graph.outgoing_edges(1).size(), 0u);
}

// Петля u - u хранится одной дугой, а не двумя
TEST(Graph, UndirectedSelfLoop) {
    UndirectedGraph<int, int> graph;
    graph.add_vertex(0);
    graph.add_edge(0, 0, 1);
    EXPECT_EQ(graph.get_edge_count(), 1u);
    EXPECT_EQ(graph.outgoing_edges(0).size(), 1u);
    EXPECT_TRUE(graph.remove_edge(0, 0));
    EXPECT_EQ(graph.get_edge_count(), 0u);
}

// Из двух параллельных рёбер с разным весом удаляются обе дуги одного ребра
TEST(Graph, UndirectedParallelEdgesStayConsistent) {
    UndirectedGraph<int, int> graph;
    graph.add_vertex(0);
    graph.add_vertex(1);
    graph.add_edge(0, 1, 3);
    graph.add_edge(0, 1, 8);
    graph.remove_edge(0, 1);
    ASSERT_EQ(graph.outgoing_edges(0).size(), 1u);
    ASSERT_EQ(graph.outgoing_edges(1).size(), 1u);
    EXPECT_EQ(graph.outgoing_edges(0).begin()->weight, graph.outgoing_edges(1).begin()->weight);
}

// Бесконечность означает «пути нет», дуга такого веса бессмысленна
TEST(Graph, InfiniteWeightRejected) {
    DirectedGraph<int, double> graph;
    graph.add_vertex(0);
    EXPECT_THROW(graph.add_edge(0, 0, WeightTraits<double>::infinity()), std::invalid_argument);
}

TEST(Graph, CopyIsDeep) {
    DirectedGraph<std::string, int> graph;
    graph.add_vertex("a");
    graph.add_vertex("b");
    graph.add_edge(0, 1, 1);

    DirectedGraph<std::string, int> copy = graph;
    copy.add_vertex("c");
    copy.add_edge(1, 2, 1);
    EXPECT_EQ(graph.get_vertex_count(), 2u);
    EXPECT_EQ(graph.get_edge_count(), 1u);
    EXPECT_FALSE(graph.find_vertex("c").has_value());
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

TEST(WeightTraits, MinutesAsHoursAndMinutes) {
    using Traits = WeightTraits<minutes>;
    EXPECT_EQ(Traits::parse("1:30"), minutes(90));
    EXPECT_EQ(Traits::parse("45"), minutes(45));
    EXPECT_EQ(Traits::parse("-0:15"), minutes(-15));
    EXPECT_EQ(Traits::to_string(minutes(125)), "2:05");
    EXPECT_EQ(Traits::to_string(minutes(-15)), "-0:15");
    EXPECT_TRUE(Traits::is_infinite(Traits::add(Traits::infinity(), minutes(5))));
}

TEST(WeightTraits, BadMinutesRejected) {
    using Traits = WeightTraits<minutes>;
    EXPECT_THROW(Traits::parse("1:75"), std::invalid_argument); // Минут больше 59
    EXPECT_THROW(Traits::parse("1:5"), std::invalid_argument);  // Минуты - двумя цифрами
}

// Строка "a b 5" - дуга с весом, "a b" - вес 1, одинокая метка - вершина без дуг
TEST(GraphText, ParseEdgesVerticesAndComments) {
    DirectedGraph<std::string, int> graph;
    parse_graph<int>("a b 5\n  b c   # вес по умолчанию\n\nd\n# комментарий\n", graph);
    ASSERT_EQ(graph.get_vertex_count(), 4u);
    EXPECT_EQ(graph.get_edge_count(), 2u);
    EXPECT_EQ(graph.outgoing_edges(0).begin()->weight, 5);
    EXPECT_EQ(graph.outgoing_edges(1).begin()->weight, 1);
    EXPECT_EQ(graph.get_label(3), "d");
}

TEST(GraphText, ErrorNamesTheLine) {
    DirectedGraph<std::string, int> graph;
    try {
        parse_graph<int>("a b 1\na b c d\n", graph);
        FAIL() << "expected an error";
    } catch (const std::invalid_argument& error) {
        EXPECT_EQ(std::string(error.what()).rfind("Line 2:", 0), 0u); // Сообщение начинается с номера строки
    }
}

TEST(GraphText, BadWeightRejected) {
    DirectedGraph<std::string, int> graph;
    EXPECT_THROW(parse_graph<int>("a b x\n", graph), std::invalid_argument);
}

TEST(GraphText, FormatRoundTrip) {
    UndirectedGraph<std::string, minutes> graph;
    parse_graph<minutes>("a b 1:30\nb c 0:05\nlonely\n", graph);
    std::string text = format_graph(graph);

    UndirectedGraph<std::string, minutes> again;
    parse_graph<minutes>(text, again);
    EXPECT_EQ(again.get_vertex_count(), 4u);
    EXPECT_EQ(again.get_edge_count(), 2u);
    EXPECT_EQ(format_graph(again), text);
}
