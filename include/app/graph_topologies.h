#ifndef GRAPH_TOPOLOGIES_H
#define GRAPH_TOPOLOGIES_H

#include "gen/topology.h"

struct GraphTopologyOption {
    const Topology& topology;
    bool grid_layout = false;
};

inline constexpr GraphTopologyOption graph_topologies[] = {
    {topologies::random}, {topologies::grid, true}, {topologies::tree},
    {topologies::dag}, {topologies::complete}, {topologies::scale_free}
};

#endif
