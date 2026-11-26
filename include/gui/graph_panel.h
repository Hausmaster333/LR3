#ifndef GRAPH_PANEL_H
#define GRAPH_PANEL_H

#include "metro/metro.h"
#include "app/registry.h"
#include "gen/graph_generator.h"
#include "graph/graph_text.h"
#include "gui/canvas.h"
#include "imgui.h"
#include <chrono>
#include <map>
#include <optional>
#include <string>
#include <vector>

// Вкладка графа для одного типа весов W: ввод (генератор, текст, мышь), холст,
// запуск алгоритма с замером времени и пошаговый показ по журналу шагов
template <class W>
class GraphPanel {
    private:
        using Label = std::string;
        using Registry = AlgorithmRegistry<Label, W>;
        using Traits = WeightTraits<W>;
        enum Task { PATHS, TOPO, METRO_AREA };

        static constexpr size_t DRAW_LIMIT = 2000; // Больше вершин не рисуем и не пишем журнал
        static constexpr size_t TEXT_LIMIT = 5000; // Больше рёбер в текст сами не выгружаем
        static constexpr float RADIUS = 16.0f;

        // Состояние после step шагов журнала
        struct StepView {
            std::vector<int> mark; // 0 - не тронута, 1 - в работе (в очереди, в стеке), 2 - готова
            std::vector<std::string> note; // Подпись под вершиной
            size_t current = NO_VERTEX;
            size_t arc_from = NO_VERTEX;
            size_t arc_to = NO_VERTEX;
            bool checked_arc = false;
            bool improved = false;
            std::string comparison;
            std::vector<std::pair<std::string, std::string>> queue; // Массив кучи: вершина, приоритет
        };

        UnqPtr<Graph<Label, W>> graph;
        std::vector<ImVec2> positions;
        Camera camera;
        bool fit_pending = true;
        int layout_iterations = 0; // Сколько шагов силовой раскладки осталось
        float temperature = 0;

        GeneratorParams generator;
        int topology = 0;
        int vertex_count = 12;
        bool directed = true;
        std::string text;
        std::string file_path = "graph.txt";
        std::string new_edge_weight = "1";
        std::string message;
        bool message_is_error = false;

        int task = PATHS;
        int path_algorithm = 0;
        int topo_algorithm = 0;
        size_t source = NO_VERTEX;
        size_t destination = NO_VERTEX; // Конец отображаемого пути
        size_t dragging = NO_VERTEX;
        size_t edge_start = NO_VERTEX; // Начало ребра, которое тянут правой кнопкой

        std::optional<PathResult<W>> path_result;
        std::optional<TopoResult> topo_result;
        std::optional<HasseDiagram<size_t>> area;
        double elapsed_ms = 0;
        size_t queue_arity = 0;
        Trace<W> path_trace;
        Trace<Label> topo_trace;
        StepPlayer player;
        StepView view;

        void say(const std::string& text, bool error);
        void clear_results();
        UnqPtr<Graph<Label, W>> empty_graph(bool is_directed) const;
        const DirectedGraph<Label, W>& as_directed() const; // Неориентированный - std::invalid_argument

        bool drawable() const { return graph->get_vertex_count() <= DRAW_LIMIT; }

        // Новый граф на месте старого: позиции по кругу, затем силовая раскладка
        void replace_graph(UnqPtr<Graph<Label, W>> next, bool grid);
        void start_layout();

        // Фрюхтерман-Рейнгольд: вершины отталкиваются, рёбра стягивают; O(V²) за шаг
        void layout_step();
        void generate_graph();
        void metro_example();

        // Разбор текста в новый граф: при ошибке старый остаётся как был
        void apply_text();
        Label free_label() const;
        void after_edit();

        // ---------- Запуск ----------

        void run();

        // Повтор журнала до шага player.step: очередь - такая же куча, поэтому её массив совпадает
        void rebuild_view();

        // ---------- Левая колонка ----------

        void draw_input();
        bool choose_station(const char* label, size_t& station);
        void draw_algorithm();
        void draw_queue();
        void draw_results();

        // ---------- Холст ----------

        size_t vertex_at(ImVec2 screen) const;
        void handle_mouse(bool hovered);

        // Дуги, входящие в ответ: путь до выбранной вершины, отрицательный цикл или цикл топосортировки
        std::vector<std::pair<size_t, size_t>> highlighted_arcs() const;

        struct WeightLabel {
            ImVec2 from;
            ImVec2 to;
            float shift;
            std::string text;
        };

        // Вес - у середины ребра; если там уже стоит другая подпись (рёбра пересекаются или
        // идут почти параллельно), пробуем точки ближе к концам. Под текстом - фон холста.
        static void draw_weights(ImDrawList* draw, const std::vector<WeightLabel>& labels, float font, float zoom);
        void draw_canvas();
    public:
        GraphPanel();
        void draw();
};

#include "gui/graph_panel.tpp"

#endif
