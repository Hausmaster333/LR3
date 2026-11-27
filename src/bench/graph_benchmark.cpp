#include "bench/graph_benchmark.h"
#include "algo/hasse.h"
#include "algo/shortest_paths.h"
#include <chrono>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

const char* bench_task_name(BenchTask task) {
    switch (task) {
        case BENCH_PATHS: return "paths";
        case BENCH_TOPO: return "topo";
        case BENCH_HASSE: return "hasse";
        default: return "?";
    }
}

std::vector<long long> bench_sizes(long long limit) {
    std::vector<long long> sizes;
    for (long long decade = 1000; decade <= limit; decade *= 10) {
        for (long long multiplier : {1, 2, 5}) {
            if (decade * multiplier <= limit) sizes.push_back(decade * multiplier);
        }
    }
    return sizes;
}

// Компилятор не должен выбросить вычисления, результат которых не используется
static volatile long long benchmark_sink = 0;

static void keep(long long value) {
    benchmark_sink = value;
}

// Среднее время одного запуска: быстрые повторяются, пока не наберётся 50 мс
template <class F>
static double average_ms(F run) {
    using Clock = std::chrono::steady_clock;
    int runs = 0;
    auto start = Clock::now();
    double total = 0;
    do {
        run();
        runs++;
        total = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
    } while (total < 50 && runs < 1000);
    return total / runs;
}

static DirectedGraph<int> make_bench_graph(Topology topology, long long vertices, const BenchParams& params) {
    GeneratorParams generator;
    generator.topology = topology;
    generator.vertex_count = static_cast<size_t>(vertices);
    generator.average_degree = params.average_degree;
    generator.min_weight = 1;
    generator.max_weight = 100;
    generator.seed = params.seed;
    DirectedGraph<int> graph;
    generate(graph, generator);
    return graph;
}

std::vector<BenchRow> measure_task(BenchTask task, long long vertices, const BenchParams& params,
                                   const AlgorithmRegistry<int, int>& algorithms, const std::atomic<bool>* cancel) {
    if (vertices <= 0 || vertices > 100000000LL) throw std::invalid_argument("Bad benchmark size");
    auto cancelled = [cancel] { return cancel != nullptr && cancel->load(); };
    std::vector<BenchRow> rows;
    auto add_row = [&](const std::string& name, long long edges, double ms) {
        rows.push_back(BenchRow{task, name, vertices, edges, ms});
    };

    if (task == BENCH_PATHS) {
        DirectedGraph<int> graph = make_bench_graph(params.paths_topology, vertices, params);
        for (const auto& algorithm : algorithms.paths) {
            if (cancelled()) break;
            if (algorithm.limit_benchmark_size && vertices > params.slow_path_max_vertices) continue;
            double ms = average_ms([&] { keep(algorithm.run(graph, 0, nullptr).distance.get_count()); });
            add_row(algorithm.name, static_cast<long long>(graph.get_edge_count()), ms);
        }
    } else if (task == BENCH_TOPO) {
        DirectedGraph<int> graph = make_bench_graph(topologies::dag, vertices, params);
        for (const auto& algorithm : algorithms.topo_sorts) {
            if (cancelled()) break;
            double ms = average_ms([&] { keep(algorithm.run(graph, [](size_t v) { return static_cast<int>(v); }, nullptr).order.get_count()); });
            add_row(algorithm.name, static_cast<long long>(graph.get_edge_count()), ms);
        }
    } else if (task == BENCH_HASSE && vertices <= params.hasse_max_vertices) {
        DirectedGraph<int> relation = make_bench_graph(topologies::dag, vertices, params);
        for (const auto& algorithm : algorithms.hasse) {
            if (cancelled()) break;
            double ms = average_ms([&] { keep(algorithm.run(relation, nullptr).covers.get_edge_count()); });
            add_row(algorithm.name, static_cast<long long>(relation.get_edge_count()), ms);
        }
    }
    return rows;
}

// ---------- CSV ----------

void save_bench_csv(const std::string& path, const std::vector<BenchRow>& rows) {
    std::ofstream file(path);
    file << BENCH_CSV_HEADER << '\n' << std::fixed << std::setprecision(6);
    for (const BenchRow& row : rows) {
        if (row.algorithm.find(',') != std::string::npos) throw std::invalid_argument("Comma in algorithm name");
        file << bench_task_name(row.task) << ',' << row.algorithm << ',' << row.vertices << ',' << row.edges << ','
             << row.ms << '\n';
    }
    if (!file) throw std::runtime_error("Cannot write " + path);
}

// Строка без '\n' и '\r': файл мог прийти из другой ОС
static bool read_line(std::istream& file, std::string& line) {
    if (!std::getline(file, line)) return false;
    if (!line.empty() && line.back() == '\r') line.pop_back();
    return true;
}

static BenchTask parse_task(const std::string& name) {
    for (int task = 0; task < BENCH_TASK_COUNT; task++) {
        if (name == bench_task_name(static_cast<BenchTask>(task))) return static_cast<BenchTask>(task);
    }
    throw std::runtime_error("Unknown task: " + name);
}

std::vector<BenchRow> load_bench_csv(const std::string& path) {
    std::ifstream file(path);
    if (!file) throw std::runtime_error("Cannot open " + path);

    std::vector<BenchRow> rows;
    std::string line;
    if (!read_line(file, line) || line != BENCH_CSV_HEADER) throw std::runtime_error("Not a benchmark CSV: " + path);
    while (read_line(file, line)) {
        if (line.empty()) continue;

        std::istringstream row(line);
        std::string cells[5]; // Недостающая ячейка останется пустой, и разбор числа ниже упадёт
        for (std::string& cell : cells) std::getline(row, cell, ',');
        try {
            rows.push_back(BenchRow{parse_task(cells[0]), cells[1], std::stoll(cells[2]), std::stoll(cells[3]),
                                    std::stod(cells[4])});
        } catch (const std::logic_error&) {
            throw std::runtime_error("Bad CSV line: " + line);
        }
    }
    return rows;
}
