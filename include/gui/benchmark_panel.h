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

// Замеры идут в фоновом потоке, чтобы окно не зависало; результаты под mutex
class BenchmarkPanel {
    private:
        BenchParams params;
        int max_exponent = 5;
        int hasse_limit = 5000;
        float degree = 8;
        int topology = 0; // Индекс в PATH_TOPOLOGIES
        int seed = 42;

        static constexpr Topology PATH_TOPOLOGIES[] = {Topology::Random, Topology::Grid, Topology::ScaleFree};

        std::thread worker;
        std::atomic<bool> running{false};
        std::atomic<bool> cancel{false};
        std::mutex mutex;
        std::vector<BenchRow> results;
        std::string status = "Готово к запуску";

        std::string csv_path = "benchmarks/results.csv";
        bool per_edge = false; // Нс на одно ребро вместо общего времени

        void set_status(const std::string& text);
        void start();
        void draw_controls();

        // По линии на алгоритм задачи; имена берутся из самих строк, так что CSV тоже рисуется
        void plot_task(BenchTask task, const char* title, const std::vector<BenchRow>& data, ImVec2 size);
        static void draw_table(const std::vector<BenchRow>& data);
    public:
        ~BenchmarkPanel();
        void draw();
};

#endif
