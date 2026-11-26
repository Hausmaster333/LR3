#include "algo/registry.h"
#include "bench/graph_benchmark.h"
#include <gtest/gtest.h>
#include <cmath>
#include <filesystem>
#include <fstream>

TEST(BenchmarkTest, MeasureRunsEveryAlgorithmOfTask) {
    BenchParams params;
    params.average_degree = 3;
    using Registry = AlgorithmRegistry<int, int>;
    EXPECT_EQ(measure_task(BENCH_PATHS, 1000, params).size(), Registry::path_count);
    EXPECT_EQ(measure_task(BENCH_TOPO, 1000, params).size(), Registry::topo_count);

    std::vector<BenchRow> rows = measure_task(BENCH_HASSE, 1000, params);
    ASSERT_EQ(rows.size(), Registry::hasse_count);
    for (const BenchRow& row : rows) {
        EXPECT_EQ(row.vertices, 1000);
        EXPECT_EQ(row.edges, 3000);
        EXPECT_FALSE(std::isnan(row.ms));
    }
}

TEST(BenchmarkTest, SlowAlgorithmsSkippedAboveLimits) {
    BenchParams params;
    params.average_degree = 2;
    params.bellman_ford_max_vertices = 1000;
    params.hasse_max_vertices = 1000;
    using Registry = AlgorithmRegistry<int, int>;
    EXPECT_EQ(measure_task(BENCH_PATHS, 2000, params).size(), Registry::path_count - 1);
    EXPECT_TRUE(measure_task(BENCH_HASSE, 2000, params).empty());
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

TEST(BenchmarkTest, BadCsvRejected) {
    std::string path = (std::filesystem::temp_directory_path() / "graph_benchmark_bad.csv").u8string();
    std::ofstream(path) << BENCH_CSV_HEADER << "\npaths,x,notanumber,1,1\n";
    EXPECT_THROW(load_bench_csv(path), std::runtime_error);
    std::filesystem::remove(path);
}

TEST(BenchmarkTest, SizesGoOneTwoFive) {
    EXPECT_EQ(bench_sizes(20000), (std::vector<long long>{1000, 2000, 5000, 10000, 20000}));
}
