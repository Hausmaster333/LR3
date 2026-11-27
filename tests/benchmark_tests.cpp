#include "app/algorithms_hub.h"
#include "bench/graph_benchmark.h"
#include <gtest/gtest.h>
#include <cmath>
#include <filesystem>
#include <fstream>

TEST(BenchmarkTest, MeasureRunsEveryAlgorithmOfTask) {
    BenchParams params;
    params.average_degree = 3;
    const auto algorithms = algorithms_hub<int>();
    EXPECT_EQ(measure_task(BENCH_PATHS, 1000, params, algorithms).size(), algorithms.paths.size());

    std::vector<BenchRow> rows = measure_task(BENCH_HASSE, 1000, params, algorithms);
    ASSERT_EQ(rows.size(), algorithms.hasse.size());
    for (const BenchRow& row : rows) {
        EXPECT_EQ(row.vertices, 1000);
        EXPECT_EQ(row.edges, 3000);
        EXPECT_FALSE(std::isnan(row.ms));
    }
}

TEST(BenchmarkTest, SlowAlgorithmsSkippedAboveLimits) {
    BenchParams params;
    params.average_degree = 2;
    params.slow_path_max_vertices = 1000;
    params.hasse_max_vertices = 1000;
    const auto algorithms = algorithms_hub<int>();
    EXPECT_EQ(measure_task(BENCH_PATHS, 2000, params, algorithms).size(), algorithms.paths.size() - 1);
    EXPECT_TRUE(measure_task(BENCH_HASSE, 2000, params, algorithms).empty());
}

TEST(BenchmarkTest, CsvRoundTrip) {
    std::vector<BenchRow> rows = {{BENCH_PATHS, "Дейкстра (d = 2)", 1000, 8000, 1.25},
                                    {BENCH_HASSE, "Битовые строки", 2000, 16000, 0.5}};
    std::string path = (std::filesystem::temp_directory_path() / "graph_benchmark_test.csv").u8string();
    save_bench_csv(path, rows);
    std::vector<BenchRow> loaded = load_bench_csv(path);
    std::filesystem::remove(path);

    ASSERT_EQ(loaded.size(), 2u);
    EXPECT_EQ(loaded[0].algorithm, "Дейкстра (d = 2)");
    EXPECT_EQ(loaded[1].task, BENCH_HASSE);
    EXPECT_EQ(loaded[1].edges, 16000);
    EXPECT_DOUBLE_EQ(loaded[0].ms, 1.25);
}

TEST(BenchmarkTest, LoadsSupportedRowsFromOldCsv) {
    std::string path = (std::filesystem::temp_directory_path() / "graph_benchmark_old.csv").u8string();
    std::ofstream(path) << BENCH_CSV_HEADER << "\npaths,x,1000,42,1\ntopo,y,1000,42,2\nhasse,z,1000,42,3\n";
    std::vector<BenchRow> rows = load_bench_csv(path);
    std::filesystem::remove(path);
    ASSERT_EQ(rows.size(), 2u);
    EXPECT_EQ(rows[0].task, BENCH_PATHS);
    EXPECT_EQ(rows[1].task, BENCH_HASSE);
}

TEST(BenchmarkTest, BadCsvRejected) {
    std::string path = (std::filesystem::temp_directory_path() / "graph_benchmark_bad.csv").u8string();
    std::ofstream(path) << BENCH_CSV_HEADER << "\npaths,x,notanumber,1,1\n";
    EXPECT_THROW(load_bench_csv(path), std::runtime_error);
    std::filesystem::remove(path);
}

TEST(BenchmarkTest, SizesGoOneTwoFive) {
    EXPECT_EQ(bench_sizes(20000), (std::vector<long long>{1000, 2000, 5000, 10000, 20000}));
}

TEST(RegistryTest, CustomPathRunsAloneInBenchmark) {
    AlgorithmRegistry<int> algorithms;
    int calls = 0;
    algorithms.paths.add({"Custom", [&calls](const Graph<int>& graph, size_t source, const StepHandler<int>& on_step) {
        ++calls;
        return dijkstra(graph, source, 3, on_step);
    }, 3});

    BenchParams params;
    auto rows = measure_task(BENCH_PATHS, 10, params, algorithms);
    ASSERT_EQ(rows.size(), 1u);
    EXPECT_EQ(rows.front().algorithm, "Custom");
    EXPECT_GT(calls, 0);
    EXPECT_TRUE(measure_task(BENCH_HASSE, 10, params, algorithms).empty());
}

TEST(RegistryTest, RejectsIncompleteAndDuplicateEntries) {
    AlgorithmRegistry<int> algorithms;
    EXPECT_THROW(algorithms.paths.add({"Missing", nullptr}), std::invalid_argument);
    EXPECT_THROW(algorithms.paths.add({"", bellman_ford<Graph<int>>}), std::invalid_argument);
    algorithms.paths.add({"Test", bellman_ford<Graph<int>>});
    EXPECT_THROW(algorithms.paths.add(algorithms.paths[0]), std::invalid_argument);
    EXPECT_EQ(algorithms.paths.size(), 1u);
}
