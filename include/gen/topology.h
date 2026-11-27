#ifndef TOPOLOGY_H
#define TOPOLOGY_H

#include <cstddef>
#include <functional>
#include <random>
#include <utility>

struct TopologyBuilder {
    size_t vertex_count;
    bool directed;
    double average_degree;
    std::mt19937_64& random;
    std::function<void(size_t, size_t)> edge;

    size_t below(size_t limit);
    std::pair<size_t, size_t> distinct_pair();
    size_t requested_edge_count() const;
};

struct Topology {
    const char* name;
    std::function<void(TopologyBuilder&)> connect;
};

namespace topologies {
    extern const Topology random, grid, tree, dag, complete, scale_free;
}

size_t grid_columns(size_t count);

#endif
