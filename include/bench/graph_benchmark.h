#ifndef GRAPH_BENCHMARK_H
#define GRAPH_BENCHMARK_H

#include "gen/graph_generator.h"
#include <atomic>
#include <cmath>
#include <string>
#include <vector>

// Сравнение алгоритмов одной задачи на одних и тех же сгенерированных графах.
// Участники берутся из AlgorithmRegistry. STL здесь только в обвязке замеров.
enum BenchTask { BENCH_PATHS, BENCH_TOPO, BENCH_HASSE, BENCH_TASK_COUNT };

const char* bench_task_name(BenchTask task); // Имя задачи в CSV: paths, topo, hasse

// Одна точка графика: алгоритм на графе из vertices вершин
struct BenchRow {
    BenchTask task = BENCH_PATHS;
    std::string algorithm;
    long long vertices = 0;
    long long edges = 0;
    double ms = NAN;
};

struct BenchParams {
    long long max_vertices = 1000000;
    long long hasse_max_vertices = 5000; // Хассе квадратичен по памяти и времени
    long long bellman_ford_max_vertices = 100000; // O(V·E)
    double average_degree = 8;
    Topology paths_topology = Topology::Random;
    unsigned seed = 42;
    bool enabled[BENCH_TASK_COUNT] = {true, true, true};
};

// n = 1, 2, 5 * 10^k от 1000 до limit
std::vector<long long> bench_sizes(long long limit);

// Все алгоритмы задачи на одном графе из vertices вершин; cancel проверяется между ними.
// Беллман-Форд и Хассе выше своих лимитов пропускаются.
std::vector<BenchRow> measure_task(BenchTask task, long long vertices, const BenchParams& params,
                                   const std::atomic<bool>* cancel = nullptr);

constexpr const char* BENCH_CSV_HEADER = "task,algorithm,vertices,edges,ms";

// Запятая в имени алгоритма - std::invalid_argument, ошибка записи - std::runtime_error
void save_bench_csv(const std::string& path, const std::vector<BenchRow>& rows);
// Чужой или битый файл - std::runtime_error
std::vector<BenchRow> load_bench_csv(const std::string& path);

#endif
