#include "gui/benchmark_panel.h"
#include <algorithm>
#include <cmath>

void BenchmarkPanel::set_status(const std::string& text) {
    std::lock_guard<std::mutex> lock(mutex);
    status = text;
}

void BenchmarkPanel::start() {
    if (running) return;
    if (worker.joinable()) worker.join();

    params.max_vertices = 1;
    for (int step = 0; step < max_exponent; step++) params.max_vertices *= 10;
    params.hasse_max_vertices = hasse_limit;
    params.average_degree = degree;
    params.paths_topology = path_topologies[topology].topology;
    params.seed = static_cast<unsigned>(seed);
    {
        std::lock_guard<std::mutex> lock(mutex);
        results.clear();
    }
    cancel = false;
    running = true;

    BenchParams run_params = params;
    worker = std::thread([this, run_params] {
        try {
            for (long long vertices : bench_sizes(run_params.max_vertices)) {
                for (int task = 0; task < BENCH_TASK_COUNT; task++) {
                    if (cancel) break;
                    if (!run_params.enabled[task]) continue;
                    set_status(std::string("Замер: ") + bench_task_name(static_cast<BenchTask>(task))
                               + ", n = " + std::to_string(vertices) + " ...");
                    std::vector<BenchRow> rows = measure_task(static_cast<BenchTask>(task), vertices,
                                                              run_params, algorithms, &cancel);
                    std::lock_guard<std::mutex> lock(mutex);
                    results.insert(results.end(), rows.begin(), rows.end());
                }
                if (cancel) break;
            }
            set_status(cancel ? "Остановлено" : "Готово");
        } catch (const std::exception& error) {
            set_status(std::string("Ошибка: ") + error.what());
        }
        running = false;
    });
}

void BenchmarkPanel::draw_controls() {
    bool locked = running;
    float scale = ImGui::GetStyle().FontScaleDpi;
    ImGui::BeginDisabled(locked);
    ImGui::SetNextItemWidth(160 * scale);
    ImGui::SliderInt("max n = 10^k", &max_exponent, 3, 7);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(160 * scale);
    ImGui::SliderInt("max n для Хассе", &hasse_limit, 1000, 20000, "%d", ImGuiSliderFlags_Logarithmic);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(120 * scale);
    ImGui::SliderFloat("степень", &degree, 1, 20, "%.0f");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(160 * scale);
    if (ImGui::BeginCombo("граф для путей", path_topologies[topology].topology.name)) {
        for (int index = 0; index < static_cast<int>(std::size(path_topologies)); index++) {
            if (ImGui::Selectable(path_topologies[index].topology.name, index == topology)) topology = index;
        }
        ImGui::EndCombo();
    }
    ImGui::SameLine();
    ImGui::SetNextItemWidth(100 * scale);
    ImGui::InputInt("seed", &seed);
    ImGui::Checkbox("пути", &params.enabled[BENCH_PATHS]);
    ImGui::SameLine();
    ImGui::Checkbox("топосортировка", &params.enabled[BENCH_TOPO]);
    ImGui::SameLine();
    ImGui::Checkbox("Хассе", &params.enabled[BENCH_HASSE]);
    ImGui::EndDisabled();
    if (max_exponent >= 7) {
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(1.0f, 0.7f, 0.3f, 1.0f),
                           "10^7: минуты и гигабайты. Удобнее ./benchmark --max 1e7 и «Загрузить CSV»");
    }

    if (!locked && ImGui::Button("Запустить")) start();
    if (locked && ImGui::Button("Остановить")) cancel = true;
    ImGui::SameLine();
    {
        std::lock_guard<std::mutex> lock(mutex);
        ImGui::Text("%s", status.c_str());
    }

    ImGui::SetNextItemWidth(300 * scale);
    input_line("##csv", csv_path);
    ImGui::SameLine();
    ImGui::BeginDisabled(locked);
    if (ImGui::Button("Сохранить CSV")) {
        try {
            std::lock_guard<std::mutex> lock(mutex);
            save_bench_csv(csv_path, results);
            status = "Сохранено: " + csv_path;
        } catch (const std::exception& error) {
            status = std::string("Ошибка: ") + error.what();
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Загрузить CSV")) {
        try {
            std::vector<BenchRow> loaded = load_bench_csv(csv_path);
            std::lock_guard<std::mutex> lock(mutex);
            results = std::move(loaded);
            status = "Загружено: " + csv_path;
        } catch (const std::exception& error) {
            set_status(std::string("Ошибка: ") + error.what());
        }
    }
    ImGui::EndDisabled();
    ImGui::SameLine(0, 30);
    ImGui::Checkbox("нс на ребро", &per_edge);
}

void BenchmarkPanel::plot_task(BenchTask task, const char* title, const std::vector<BenchRow>& data, ImVec2 size) {
    if (!ImPlot::BeginPlot(title, size)) return;
    // Точки приходят по ходу замера, поэтому оси подстраиваются каждый кадр
    ImPlot::SetupAxes("вершин", per_edge ? "нс на ребро" : "мс", ImPlotAxisFlags_AutoFit, ImPlotAxisFlags_AutoFit);
    ImPlot::SetupAxisScale(ImAxis_X1, ImPlotScale_Log10);
    if (!per_edge) ImPlot::SetupAxisScale(ImAxis_Y1, ImPlotScale_Log10);
    ImPlot::SetupLegend(ImPlotLocation_NorthWest);

    std::vector<std::string> names;
    for (const BenchRow& row : data) {
        if (row.task == task && std::find(names.begin(), names.end(), row.algorithm) == names.end()) {
            names.push_back(row.algorithm);
        }
    }
    for (const std::string& name : names) {
        std::vector<double> xs;
        std::vector<double> ys;
        for (const BenchRow& row : data) {
            if (row.task != task || row.algorithm != name || std::isnan(row.ms)) continue;
            xs.push_back(static_cast<double>(row.vertices));
            ys.push_back(per_edge ? row.ms * 1e6 / static_cast<double>(std::max(1LL, row.edges)) : row.ms);
        }
        ImPlotSpec spec;
        spec.Marker = ImPlotMarker_Circle;
        spec.LineWeight = 2.0f;
        ImPlot::PlotLine(name.c_str(), xs.data(), ys.data(), static_cast<int>(xs.size()), spec);
    }
    ImPlot::EndPlot();
}

void BenchmarkPanel::draw_table(const std::vector<BenchRow>& data) {
    ImGuiTableFlags flags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY;
    if (!ImGui::BeginTable("##results", 5, flags)) return;
    ImGui::TableSetupScrollFreeze(0, 1);
    for (const char* title : {"задача", "алгоритм", "вершин", "рёбер", "мс"}) ImGui::TableSetupColumn(title);
    ImGui::TableHeadersRow();
    for (const BenchRow& row : data) {
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::TextUnformatted(bench_task_name(row.task));
        ImGui::TableNextColumn();
        ImGui::TextUnformatted(row.algorithm.c_str());
        ImGui::TableNextColumn();
        ImGui::Text("%lld", row.vertices);
        ImGui::TableNextColumn();
        ImGui::Text("%lld", row.edges);
        ImGui::TableNextColumn();
        ImGui::Text("%.3f", row.ms);
    }
    ImGui::EndTable();
}

BenchmarkPanel::~BenchmarkPanel() {
    cancel = true;
    if (worker.joinable()) worker.join();
}

void BenchmarkPanel::draw() {
    draw_controls();

    std::vector<BenchRow> data;
    {
        std::lock_guard<std::mutex> lock(mutex);
        data = results;
    }
    float table_height = 190.0f * ImGui::GetStyle().FontScaleDpi;
    float spacing = ImGui::GetStyle().ItemSpacing.x;
    ImVec2 size((ImGui::GetContentRegionAvail().x - 2 * spacing) / 3.0f,
                ImGui::GetContentRegionAvail().y - table_height);
    plot_task(BENCH_PATHS, "Кратчайшие пути", data, size);
    ImGui::SameLine();
    plot_task(BENCH_TOPO, "Топосортировка (DAG)", data, size);
    ImGui::SameLine();
    plot_task(BENCH_HASSE, "Диаграмма Хассе (DAG)", data, size);
    draw_table(data);
}
