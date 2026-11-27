#include "app/step_history.h"
#ifndef GRAPH_PANEL_H
#define GRAPH_PANEL_H

#include "metro/metro.h"
#include "app/registry.h"
#include "app/graph_topologies.h"
#include <iterator>
#include "gen/graph_generator.h"
#include "graph/graph_text.h"
#include "gui/canvas.h"
#include "imgui.h"
#include <chrono>
#include <map>
#include <optional>
#include <string>
#include <vector>

template <class W>
class GraphPanel {
    private:
        using Label = std::string;
        using Registry = AlgorithmRegistry<Label, W>;
        const Registry algorithms;
        using Traits = WeightTraits<W>;
        enum Task { PATHS, TOPO, METRO_AREA };

        static constexpr size_t DRAW_LIMIT = 2000; // Больше вершин не рисуем и не пишем журнал
        static constexpr size_t TEXT_LIMIT = 5000; // Больше рёбер в текст сами не выгружаем
        static constexpr float RADIUS = 16.0f;

        struct StepView {
            std::vector<int> mark;
            std::vector<std::string> note;
            std::optional<size_t> current;
            std::optional<std::pair<size_t, size_t>> arc;
            bool checked_arc = false;
            bool improved = false;
            std::string comparison;
            std::vector<std::pair<std::string, std::string>> queue;
        };

        UnqPtr<Graph<W>> graph;
        VertexLabels<Label> names;
        std::vector<ImVec2> positions;
        Camera camera;
        bool fit_pending = true;
        int layout_iterations = 0;
        float temperature = 0;

        GeneratorParams generator;
        int topology = 0;
        int vertex_count = 12;
        bool directed = true;
        std::string text;
        std::string file_path = "graph.txt";
        std::string message;
        bool message_is_error = false;

        bool metro_mode;
        int minute_limit = 15;
        int task = PATHS;
        int path_algorithm = 0;
        int topo_algorithm = 0;
        std::optional<size_t> source;
        std::optional<size_t> destination;
        std::optional<size_t> dragging;

        std::optional<PathResult<W>> path_result;
        std::optional<TopoResult> topo_result;
        std::optional<MetroArea> area;
        double elapsed_ms = 0;
        size_t queue_arity = 0;
        StepHistory<W> path_trace;
        StepHistory<Label> topo_trace;
        StepPlayer player;
        StepView view;

        void say(const std::string& text, bool error);
        void clear_results();
        UnqPtr<Graph<W>> empty_graph(bool is_directed) const;
        const DirectedGraph<W>& as_directed() const;

        bool drawable() const { return graph->get_vertex_count() <= DRAW_LIMIT; }

        void replace_graph(UnqPtr<Graph<W>> next, VertexLabels<Label> next_names, bool grid);
        void start_layout();

        void layout_step();
        void generate_graph();
        void metro_example();

        void apply_text();

        void run();

        void rebuild_view();

        void draw_input();
        bool choose_station(const char* label, std::optional<size_t>& station);
        void draw_algorithm();
        void draw_queue();
        void draw_results();

        std::optional<size_t> vertex_at(ImVec2 screen) const;
        void handle_mouse(bool hovered);

        std::vector<std::pair<size_t, size_t>> highlighted_arcs() const;

        struct WeightLabel {
            ImVec2 from;
            ImVec2 to;
            float shift;
            std::string text;
        };

        static void draw_weights(ImDrawList* draw, const std::vector<WeightLabel>& labels, float font, float zoom);
        void draw_canvas();
    public:
        enum class Mode { Graph, Metro };
        explicit GraphPanel(Registry algorithms, Mode mode = Mode::Graph);
        void draw();
};

#include "gui/graph_panel.tpp"

#endif
