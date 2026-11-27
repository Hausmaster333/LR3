#ifndef BENCHMARK_PANEL_H
#define BENCHMARK_PANEL_H

#include "bench/graph_benchmark.h"
#include "gui/canvas.h"
#include "imgui.h"
#include "implot.h"
#include <atomic>
#include <cmath>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

class BenchmarkPanel {
    private:
        const AlgorithmRegistry<int, int> algorithms;
        BenchParams params;
        int max_exponent = 5;
        int hasse_limit = 5000;
        float degree = 8;
        int topology = 0; // Индекс в path_topologies
        int seed = 42;

        std::thread worker;
        std::atomic<bool> running{false};
        std::atomic<bool> cancel{false};
        std::mutex mutex;
        std::vector<BenchRow> results;
        std::string status = "Готово к запуску";

        std::string csv_path = "benchmarks/results.csv";
        bool per_edge = false;

        void set_status(const std::string& text);
        void start();
        void draw_controls();

        void plot_task(BenchTask task, const char* title, const std::vector<BenchRow>& data, ImVec2 size);
        static void draw_table(const std::vector<BenchRow>& data);
    public:
        explicit BenchmarkPanel(AlgorithmRegistry<int, int> registry) : algorithms(std::move(registry)) {}
        ~BenchmarkPanel();
        void draw();
};

#endif
