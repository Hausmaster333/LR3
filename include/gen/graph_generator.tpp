#include "gen/graph_generator.h"
#include <cmath>
#include <stdexcept>

void validate_generator_params(const GeneratorParams& params);

template <class W>
void generate(Graph<W>& graph, const GeneratorParams& params) {
    validate_generator_params(params);
    if (graph.get_vertex_count() != 0) throw std::invalid_argument("Generator needs an empty graph");
    if (!params.topology.connect) throw std::invalid_argument("Missing topology rule");
    std::mt19937_64 random(params.seed);
    std::uniform_real_distribution<double> weight_value(params.min_weight, params.max_weight);
    std::bernoulli_distribution negative(params.negative_share);
    TopologyBuilder builder{params.vertex_count, graph.is_directed(), params.average_degree, random,
                            [&](size_t from, size_t to) {
                                double weight = weight_value(random);
                                if (negative(random)) weight = -std::fabs(weight);
                                graph.add_edge(from, to, WeightTraits<W>::from_double(weight));
                            }};
    try {
        while (graph.get_vertex_count() < params.vertex_count) graph.add_vertex();
        params.topology.connect(builder);
    } catch (...) {
        graph.clear();
        throw;
    }
}
