#ifndef GRAPH_BENCHMARK_H
#define GRAPH_BENCHMARK_H

#include "app/registry.h"
#include "gen/graph_generator.h"
#include <atomic>
#include <cmath>
#include <string>
#include <vector>

enum BenchTask { BENCH_PATHS, BENCH_TOPO, BENCH_HASSE, BENCH_TASK_COUNT };

const char* bench_task_name(BenchTask task);

struct BenchRow {
    BenchTask task = BENCH_PATHS;
    std::string algorithm;
    long long vertices = 0;
    long long edges = 0;
    double ms = NAN;
};

struct BenchmarkTopology {
    const char* cli_name;
    const Topology& topology;
};

inline constexpr BenchmarkTopology path_topologies[] = {
    {"random", topologies::random}, {"grid", topologies::grid}, {"scalefree", topologies::scale_free}
};

struct BenchParams {
    long long max_vertices = 1000000;
    long long hasse_max_vertices = 5000;
    long long slow_path_max_vertices = 100000;
    double average_degree = 8;
    Topology paths_topology = topologies::random;
    unsigned seed = 42;
    bool enabled[BENCH_TASK_COUNT] = {true, true, true};
};

std::vector<long long> bench_sizes(long long limit);

std::vector<BenchRow> measure_task(BenchTask task, long long vertices, const BenchParams& params,
                                   const AlgorithmRegistry<int, int>& algorithms,
                                   const std::atomic<bool>* cancel = nullptr);

constexpr const char* BENCH_CSV_HEADER = "task,algorithm,vertices,edges,ms";

void save_bench_csv(const std::string& path, const std::vector<BenchRow>& rows);
std::vector<BenchRow> load_bench_csv(const std::string& path);

#endif
