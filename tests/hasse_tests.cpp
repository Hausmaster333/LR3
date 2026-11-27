#include "app/step_history.h"
#include "app/algorithms_hub.h"
#include "gen/graph_generator.h"
#include "graph/graph_text.h"
#include "graph/partial_order.h"
#include <gtest/gtest.h>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace {
    using Pairs = std::set<std::pair<std::string, std::string>>;
    using Arcs = std::set<std::pair<size_t, size_t>>;

    // Все дуги графа парами номеров вершин
    template <class W>
    Arcs arcs_of(const Graph<W>& graph) {
        Arcs result;
        for (size_t vertex = 0; vertex < graph.get_vertex_count(); vertex++) {
            for (const auto& arc : graph.edges_from(vertex)) result.insert({vertex, arc.to});
        }
        return result;
    }

    // Дуги покрытия парами меток
    Pairs covers_of(const HasseDiagram& diagram, const VertexLabels<std::string>& names) {
        Pairs pairs;
        for (const auto& [from, to] : arcs_of(diagram.covers)) {
            pairs.insert({names.get(from), names.get(to)});
        }
        return pairs;
    }

    std::set<std::string> labels(const VertexLabels<std::string>& names, const MutableArraySequence<size_t>& vertices) {
        std::set<std::string> result;
        for (size_t index = 0; index < vertices.get_count(); index++) {
            result.insert(names.get(vertices.get(index)));
        }
        return result;
    }

    size_t level_of(const HasseDiagram& diagram, const VertexLabels<std::string>& names, const std::string& label) {
        return diagram.level.get(*names.find(label));
    }

    // Отношение «a делит b» на числах 1..limit
    DirectedGraph<int> divisors_of(int limit, VertexLabels<std::string>& names) {
        MutableArraySequence<int> numbers;
        for (int number = 1; number <= limit; number++) numbers.append(number);
        PartialOrder<int> order(numbers, [](const int& a, const int& b) { return b % a == 0; });
        for (int n = 1; n <= limit; ++n) names.add(std::to_string(n));
        return order.to_graph();
    }

    // Эталон в лоб: дуга покрытия a -> b, если b достижима из a и не достижима через третью вершину
    Arcs naive_covers(const DirectedGraph<int>& graph) {
        size_t count = graph.get_vertex_count();
        std::vector<std::vector<bool>> reach(count, std::vector<bool>(count, false));
        for (size_t start = 0; start < count; start++) {
            std::vector<size_t> stack{start};
            while (!stack.empty()) {
                size_t vertex = stack.back();
                stack.pop_back();
                for (const auto& arc : graph.edges_from(vertex)) {
                    size_t next = arc.to;
                    if (!reach[start][next]) {
                        reach[start][next] = true;
                        stack.push_back(next);
                    }
                }
            }
        }
        Arcs covers;
        for (size_t a = 0; a < count; a++) {
            for (size_t b = 0; b < count; b++) {
                if (a == b || !reach[a][b]) continue;
                bool through_other = false;
                for (size_t c = 0; c < count && !through_other; c++) {
                    through_other = c != a && c != b && reach[a][c] && reach[c][b];
                }
                if (!through_other) covers.insert({a, b});
            }
        }
        return covers;
    }
}

// Покрытие делимостью: b = a * простое. 1 -> 4 и 2 -> 12 не покрытия: есть 2 и 4 (или 6) между ними
TEST(Hasse, DivisorsOfTwelveCovers) {
    VertexLabels<std::string> names;
    DirectedGraph<int> relation = divisors_of(12, names);
    for (const auto& algorithm : algorithms_hub<int>().hasse) {
        SCOPED_TRACE(algorithm.name);
        HasseDiagram diagram = algorithm.run(relation, nullptr);
        ASSERT_TRUE(diagram.is_valid());
        Pairs covers = covers_of(diagram, names);
        for (const Pairs::value_type& pair : Pairs{{"1", "2"}, {"1", "3"}, {"2", "4"}, {"2", "6"}, {"3", "6"},
                                                   {"4", "12"}, {"6", "12"}, {"1", "5"}, {"5", "10"}}) {
            EXPECT_EQ(covers.count(pair), 1u) << pair.first << " -> " << pair.second;
        }
        EXPECT_EQ(covers.count({"1", "4"}), 0u);
        EXPECT_EQ(covers.count({"2", "12"}), 0u);
    }
}

// Минимальный - только 1, максимальные - числа, которые больше ничего в 1..12 не делят
TEST(Hasse, DivisorsOfTwelveExtremesAndLevels) {
    VertexLabels<std::string> names;
    DirectedGraph<int> relation = divisors_of(12, names);
    for (const auto& algorithm : algorithms_hub<int>().hasse) {
        SCOPED_TRACE(algorithm.name);
        HasseDiagram diagram = algorithm.run(relation, nullptr);
        EXPECT_EQ(labels(names, diagram.minimal), (std::set<std::string>{"1"}));
        EXPECT_EQ(labels(names, diagram.maximal), (std::set<std::string>{"7", "8", "9", "10", "11", "12"}));
        EXPECT_EQ(level_of(diagram, names, "1"), 0u);
        EXPECT_EQ(level_of(diagram, names, "12"), 3u); // Самая длинная цепочка 1 - 2 - 4 - 12
    }
}

TEST(Hasse, LevelsFollowLongestChainRegardlessOfVertexOrder) {
    DirectedGraph<int> relation;
    VertexLabels<std::string> names;
    parse_graph<int>("end\nmiddle\nstart\nother\nstart middle\nmiddle end\nother end\n", relation, names);
    for (const auto& algorithm : algorithms_hub<int>().hasse) {
        SCOPED_TRACE(algorithm.name);
        HasseDiagram diagram = algorithm.run(relation, nullptr);
        ASSERT_TRUE(diagram.is_valid());
        EXPECT_EQ(level_of(diagram, names, "end"), 2u);
        EXPECT_EQ(level_of(diagram, names, "middle"), 1u);
        EXPECT_EQ(level_of(diagram, names, "other"), 0u);
    }
}

// Порождающие пары с лишней дугой a -> c, её повтором и петлёй c -> c
TEST(Hasse, GeneratingPairsWithNoise) {
    DirectedGraph<int> relation;
    VertexLabels<std::string> names;
    parse_graph<int>("a b\nb c\na c\na c\nc c\nd\n", relation, names);
    for (const auto& algorithm : algorithms_hub<int>().hasse) {
        SCOPED_TRACE(algorithm.name);
        HasseDiagram diagram = algorithm.run(relation, nullptr);
        EXPECT_EQ(covers_of(diagram, names), (Pairs{{"a", "b"}, {"b", "c"}}));
        EXPECT_EQ(labels(names, diagram.minimal), (std::set<std::string>{"a", "d"}));
        EXPECT_EQ(labels(names, diagram.maximal), (std::set<std::string>{"c", "d"}));
    }
}

// a <= b <= c <= a при a != b - не порядок: нарушена антисимметричность
TEST(Hasse, CycleMeansNotAnOrder) {
    DirectedGraph<int> relation;
    VertexLabels<std::string> names;
    parse_graph<int>("a b\nb c\nc a\n", relation, names);
    for (const auto& algorithm : algorithms_hub<int>().hasse) {
        SCOPED_TRACE(algorithm.name);
        HasseDiagram diagram = algorithm.run(relation, nullptr);
        EXPECT_FALSE(diagram.is_valid());
        EXPECT_EQ(diagram.cycle.get_count(), 3u);
    }
}

TEST(Hasse, AlgorithmsMatchNaiveReduction) {
    for (unsigned seed = 1; seed <= 6; seed++) {
        GeneratorParams params;
        params.topology = topologies::dag;
        params.vertex_count = 120;
        params.average_degree = seed; // От редких до плотных
        params.seed = seed;
        DirectedGraph<int> relation;
        generate(relation, params);
        Arcs expected = naive_covers(relation);

        for (const auto& algorithm : algorithms_hub<int>().hasse) {
            EXPECT_EQ(arcs_of(algorithm.run(relation, nullptr).covers), expected)
                << algorithm.name << ", seed " << seed;
        }
    }
}

// Трасса для анимации: про каждую дугу отношения сказано, оставлена она или выброшена
TEST(Hasse, TraceKeepsAndDropsEveryArc) {
    VertexLabels<std::string> names;
    DirectedGraph<int> relation = divisors_of(6, names);
    StepHistory<int> trace;
    HasseDiagram diagram = hasse_dfs(relation, append_steps_to(trace));
    size_t kept = 0;
    size_t dropped = 0;
    for (size_t index = 0; index < trace.get_count(); index++) {
        kept += trace.get(index).kind == StepKind::Keep;
        dropped += trace.get(index).kind == StepKind::Drop;
    }
    EXPECT_EQ(kept, diagram.covers.get_edge_count());
    EXPECT_EQ(kept + dropped, relation.get_edge_count());
}

// Включение подмножеств {0..3}, закодированных битовыми масками
TEST(PartialOrder, ValidOrderPasses) {
    MutableArraySequence<int> subsets;
    for (int mask = 0; mask < 16; mask++) subsets.append(mask);
    PartialOrder<int> inclusion(subsets, [](const int& a, const int& b) { return (a & ~b) == 0; });
    EXPECT_FALSE(inclusion.find_violation().has_value());
}

TEST(PartialOrder, StrictLessIsNotReflexive) {
    MutableArraySequence<int> numbers;
    for (int number = 0; number < 5; number++) numbers.append(number);
    PartialOrder<int> strict(numbers, [](const int& a, const int& b) { return a < b; });
    EXPECT_EQ(strict.find_violation()->kind, OrderViolation::NotReflexive);
}

TEST(PartialOrder, AlwaysTrueIsNotAntisymmetric) {
    MutableArraySequence<int> numbers;
    for (int number = 0; number < 5; number++) numbers.append(number);
    PartialOrder<int> everything(numbers, [](const int&, const int&) { return true; });
    EXPECT_EQ(everything.find_violation()->kind, OrderViolation::NotAntisymmetric);
}

// «Отличаются не больше чем на 1» и по возрастанию: 0 ≤ 1, 1 ≤ 2, но не 0 ≤ 2.
// Нарушение приходит с тройкой, на которой оно видно.
TEST(PartialOrder, CloseNumbersAreNotTransitive) {
    MutableArraySequence<int> numbers;
    for (int number = 0; number < 5; number++) numbers.append(number);
    PartialOrder<int> close(numbers, [](const int& a, const int& b) { return a <= b && b - a <= 1; });
    std::optional<OrderViolation> violation = close.find_violation();
    ASSERT_TRUE(violation.has_value());
    EXPECT_EQ(violation->kind, OrderViolation::NotTransitive);
    EXPECT_TRUE(close.compare(violation->first, violation->second));
    EXPECT_TRUE(close.compare(violation->second, violation->third));
    EXPECT_FALSE(close.compare(violation->first, violation->third));
}
