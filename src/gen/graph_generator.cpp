#include "gen/graph_generator.h"
#include <cmath>
#include <stdexcept>

constexpr size_t MAX_GENERATED_VERTICES = 20000000;
constexpr size_t MAX_GENERATED_EDGES = 50000000;

size_t TopologyBuilder::below(size_t limit) {
    if (limit == 0) throw std::invalid_argument("Empty random range");
    return std::uniform_int_distribution<size_t>(0, limit - 1)(random);
}

std::pair<size_t, size_t> TopologyBuilder::distinct_pair() {
    if (vertex_count < 2) throw std::invalid_argument("Need two vertices");
    size_t first = below(vertex_count);
    size_t second = below(vertex_count - 1);
    if (second >= first) ++second;
    return {first, second};
}

size_t grid_columns(size_t count) {
    size_t columns = static_cast<size_t>(std::ceil(std::sqrt(static_cast<double>(count)))); // округление вверх
    return columns == 0 ? 1 : columns;
}

size_t TopologyBuilder::requested_edge_count() const {
    if (vertex_count < 2) return 0;
    double edges = static_cast<double>(vertex_count) * average_degree / (directed ? 1.0 : 2.0);
    if (edges > static_cast<double>(MAX_GENERATED_EDGES)) throw std::invalid_argument("Too many edges requested");
    return static_cast<size_t>(std::llround(edges)); // до ближайшего целого, (-)2.5 -> (-)3, 
}

void validate_generator_params(const GeneratorParams& params) {
    if (params.vertex_count > MAX_GENERATED_VERTICES) throw std::invalid_argument("Too many vertices");
    if (!(params.min_weight <= params.max_weight)) throw std::invalid_argument("min_weight > max_weight");
    if (!(params.negative_share >= 0 && params.negative_share <= 1)) {
        throw std::invalid_argument("negative_share must be in [0, 1]");
    }
    if (!(params.average_degree >= 0)) throw std::invalid_argument("average_degree must be >= 0");
}

static void connect_random(TopologyBuilder& build) {
    size_t edges = build.requested_edge_count();
    for (size_t edge = 0; edge < edges; edge++) {
        auto [from, to] = build.distinct_pair();
        build.edge(from, to);
    }
}

static void connect_grid(TopologyBuilder& build) {
    size_t count = build.vertex_count;
    size_t columns = grid_columns(count);
    for (size_t vertex = 0; vertex < count; vertex++) {
        if ((vertex + 1) % columns != 0 && vertex + 1 < count) build.edge(vertex, vertex + 1);
        if (vertex + columns < count) build.edge(vertex, vertex + columns);
    }
}

static void connect_tree(TopologyBuilder& build) {
    size_t count = build.vertex_count;
    for (size_t vertex = 1; vertex < count; vertex++) build.edge(build.below(vertex), vertex);
}

static void connect_dag(TopologyBuilder& build) {
    size_t count = build.vertex_count;
    size_t edges = build.requested_edge_count();
    DynamicArray<size_t> position(count);
    for (size_t vertex = 0; vertex < count; vertex++) position.get(vertex) = vertex;
    for (size_t vertex = count; vertex > 1; vertex--) {
        std::swap(position.get(vertex - 1), position.get(build.below(vertex)));
    }
    for (size_t edge = 0; edge < edges; edge++) {
        auto [first, second] = build.distinct_pair();
        if (first > second) std::swap(first, second);
        build.edge(position.get(first), position.get(second));
    }
}

static void connect_complete(TopologyBuilder& build) {
    size_t count = build.vertex_count;
    if (count > 1 && count > MAX_GENERATED_EDGES / (count - 1))
        throw std::invalid_argument("Complete graph is too large");
    for (size_t from = 0; from < count; from++) {
        for (size_t to = build.directed ? 0 : from + 1; to < count; to++) {
            if (from != to) build.edge(from, to);
        }
    }
}

static void connect_scale_free(TopologyBuilder& build) {
    size_t count = build.vertex_count;
    size_t links = static_cast<size_t>(std::llround(build.average_degree / 2));
    if (links == 0) links = 1;
    size_t seed_size = links + 1 < count ? links + 1 : count;
    MutableArraySequence<size_t> endpoints;
    for (size_t from = 0; from < seed_size; from++) {
        for (size_t to = from + 1; to < seed_size; to++) {
            build.edge(to, from);
            endpoints.append(from).append(to);
        }
    }
    DynamicArray<size_t> chosen_by(count);
    for (size_t vertex = seed_size; vertex < count; vertex++) {
        chosen_by.get(vertex) = vertex + 1;
        for (size_t link = 0; link < links; link++) {
            size_t target = endpoints.get(build.below(endpoints.get_count()));
            for (int attempt = 0; attempt < 8 && chosen_by.get(target) == vertex + 1; attempt++) {
                target = endpoints.get(build.below(endpoints.get_count()));
            }
            if (chosen_by.get(target) == vertex + 1) continue;
            chosen_by.get(target) = vertex + 1;
            build.edge(vertex, target);
            endpoints.append(vertex).append(target);
        }
    }
}

const Topology topologies::random{"Случайный", connect_random};
const Topology topologies::grid{"Сетка", connect_grid};
const Topology topologies::tree{"Дерево", connect_tree};
const Topology topologies::dag{"Ациклический (DAG)", connect_dag};
const Topology topologies::complete{"Полный", connect_complete};
const Topology topologies::scale_free{"Безмасштабный", connect_scale_free};
