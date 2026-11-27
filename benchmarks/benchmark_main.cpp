// Консольный прогон: все алгоритмы каждой задачи на одних и тех же графах, результаты в CSV.
// Пример: ./benchmark --max 1e6 --degree 8 --out benchmarks/results.csv
#include "app/algorithms_hub.h"
#include "bench/graph_benchmark.h"
#include <cstdio>
#include <cstring>

namespace {
    void print_usage() {
        std::printf("Usage: benchmark [--max N] [--hasse-max N] [--bellman-ford-max N] [--degree D]\n"
                    "                 [--topology NAME] [--seed S] [--out FILE]\nTopologies:");
        for (const auto& option : path_topologies) std::printf(" %s", option.cli_name);
        std::printf("\n");
    }

    long long parse_count(const char* text) {
        double value = std::stod(text); // Разрешаем запись вида 1e6
        if (value < 1000 || value > 1e8) throw std::invalid_argument("N must be in [1e3, 1e8]");
        return static_cast<long long>(value);
    }

    Topology parse_topology(const char* text) {
        for (const auto& option : path_topologies) {
            if (std::strcmp(text, option.cli_name) == 0) return option.topology;
        }
        throw std::invalid_argument("Unknown topology");
    }
}

int main(int argc, char** argv) {
    BenchParams params;
    std::string out_path = "benchmarks/results.csv";

    try {
        for (int idx = 1; idx < argc; idx++) {
            bool has_value = idx + 1 < argc;
            if (!has_value) {
                print_usage();
                return 1;
            }
            const char* option = argv[idx];
            const char* value = argv[++idx];
            if (std::strcmp(option, "--max") == 0) {
                params.max_vertices = parse_count(value);
            } else if (std::strcmp(option, "--hasse-max") == 0) {
                params.hasse_max_vertices = parse_count(value);
            } else if (std::strcmp(option, "--bellman-ford-max") == 0) {
                params.slow_path_max_vertices = parse_count(value);
            } else if (std::strcmp(option, "--degree") == 0) {
                params.average_degree = std::stod(value);
                if (params.average_degree < 0 || params.average_degree > 100) throw std::invalid_argument("degree");
            } else if (std::strcmp(option, "--topology") == 0) {
                params.paths_topology = parse_topology(value);
            } else if (std::strcmp(option, "--seed") == 0) {
                params.seed = static_cast<unsigned>(std::stoul(value));
            } else if (std::strcmp(option, "--out") == 0) {
                out_path = value;
            } else {
                print_usage();
                return 1;
            }
        }
    } catch (const std::exception& error) {
        std::printf("Bad arguments: %s\n", error.what());
        print_usage();
        return 1;
    }

    const auto algorithms = algorithms_hub<int, int>();
    std::vector<BenchRow> rows;
    std::printf("%-6s %-22s %10s %10s %12s\n", "task", "algorithm", "vertices", "edges", "ms");
    for (int task = 0; task < BENCH_TASK_COUNT; task++) {
        for (long long size : bench_sizes(params.max_vertices)) {
            for (const BenchRow& row : measure_task(static_cast<BenchTask>(task), size, params, algorithms)) {
                rows.push_back(row);
                std::printf("%-6s %-22s %10lld %10lld %12.3f\n", bench_task_name(row.task), row.algorithm.c_str(),
                            row.vertices, row.edges, row.ms);
            }
            std::fflush(stdout);
            save_bench_csv(out_path, rows); // Сохраняем по ходу: большие n идут долго
        }
    }

    std::printf("Saved: %s\n", out_path.c_str());
    return 0;
}
