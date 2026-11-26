#include "gen/graph_generator.h"
#include <cmath>
#include <stdexcept>

const char* topology_name(Topology topology) {
    switch (topology) {
        case Topology::Random: return "Случайный";
        case Topology::Grid: return "Сетка";
        case Topology::Tree: return "Дерево";
        case Topology::Dag: return "Ациклический (DAG)";
        case Topology::Complete: return "Полный";
        case Topology::ScaleFree: return "Безмасштабный";
    }
    return "?";
}

template <> int vertex_label<int>(size_t index) { return static_cast<int>(index); }
template <> std::string vertex_label<std::string>(size_t index) { return std::to_string(index); }

size_t grid_columns(size_t count) {
    size_t columns = static_cast<size_t>(std::ceil(std::sqrt(static_cast<double>(count))));
    return columns == 0 ? 1 : columns;
}

size_t generated_edge_count(const GeneratorParams& params, bool directed) {
    double edges = static_cast<double>(params.vertex_count) * params.average_degree / (directed ? 1.0 : 2.0);
    if (edges > static_cast<double>(MAX_GENERATED_EDGES)) throw std::invalid_argument("Too many edges requested");
    return static_cast<size_t>(std::llround(edges));
}

void validate_generator_params(const GeneratorParams& params) {
    if (params.vertex_count > MAX_GENERATED_VERTICES) throw std::invalid_argument("Too many vertices");
    if (!(params.min_weight <= params.max_weight)) throw std::invalid_argument("min_weight > max_weight");
    if (!(params.negative_share >= 0 && params.negative_share <= 1)) {
        throw std::invalid_argument("negative_share must be in [0, 1]");
    }
    if (!(params.average_degree >= 0)) throw std::invalid_argument("average_degree must be >= 0");
}
