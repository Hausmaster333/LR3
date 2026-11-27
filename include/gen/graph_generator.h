#ifndef GRAPH_GENERATOR_H
#define GRAPH_GENERATOR_H

#include "graph/graph.h"
#include "gen/topology.h"

struct GeneratorParams {
    Topology topology = topologies::random;
    size_t vertex_count = 20;
    double average_degree = 3;
    double min_weight = 1;
    double max_weight = 10;
    double negative_share = 0;
    unsigned seed = 42;
};

template <class W>
void generate(Graph<W>& graph, const GeneratorParams& params);

#include "gen/graph_generator.tpp"

#endif
