#ifndef GRAPH_GENERATOR_H
#define GRAPH_GENERATOR_H

#include "graph/graph.h"
#include <string>

enum class Topology { Random, Grid, Tree, Dag, Complete, ScaleFree };
constexpr int TOPOLOGY_COUNT = 6;

const char* topology_name(Topology topology); // Название по-русски для GUI

struct GeneratorParams {
    Topology topology = Topology::Random;
    size_t vertex_count = 20;
    // Средняя степень: у неориентированного графа рёбер n·d/2, у ориентированного дуг n·d.
    // Сетка, дерево и полный граф её не используют: их число рёбер задано формой.
    double average_degree = 3;
    double min_weight = 1;
    double max_weight = 10;
    double negative_share = 0; // Доля рёбер, у которых вес взят с минусом
    unsigned seed = 42;
};

// Подпись i-й вершины сгенерированного графа
template <class V> V vertex_label(size_t index);
template <> int vertex_label<int>(size_t index);
template <> std::string vertex_label<std::string>(size_t index);

constexpr size_t MAX_GENERATED_VERTICES = 20000000;
constexpr size_t MAX_GENERATED_EDGES = 50000000;

// Ширина сетки из count вершин: строки заполняются слева направо
size_t grid_columns(size_t count);

// Сколько рёбер (дуг) даст средняя степень; слишком много - std::invalid_argument
size_t generated_edge_count(const GeneratorParams& params, bool directed);
// Неверные параметры - std::invalid_argument
void validate_generator_params(const GeneratorParams& params);

// Заполняет пустой граф. Один и тот же seed даёт один и тот же граф.
template <class V, class W>
void generate(Graph<V, W>& graph, const GeneratorParams& params);

#include "gen/graph_generator.tpp"

#endif
