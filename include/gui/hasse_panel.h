#include "app/step_history.h"
#ifndef HASSE_PANEL_H
#define HASSE_PANEL_H

#include "algo/hasse.h"
#include "app/registry.h"
#include "gen/graph_generator.h"
#include "graph/graph_text.h"
#include "graph/partial_order.h"
#include "gui/canvas.h"
#include "imgui.h"
#include <algorithm>
#include <chrono>
#include <optional>
#include <string>
#include <vector>

class HassePanel {
    private:
        using Label = std::string;
        using Registry = AlgorithmRegistry<Label, int>;
        const Registry algorithms;
        enum Source { DIVISORS, SUBSETS, PAIRS, RANDOM_DAG };

        static constexpr size_t DRAW_LIMIT = 300;
        static constexpr float RADIUS = 18.0f;
        static constexpr float LEVEL_GAP = 90.0f;
        static constexpr float COLUMN_GAP = 70.0f;

        int source = DIVISORS;
        int divisors_limit = 24;
        int subset_size = 3;
        int dag_vertices = 15;
        float dag_degree = 3;
        int seed = 42;
        std::string pairs_text = "# a b: a ≤ b, транзитивные пары можно не писать\n"
                                 "a b\na c\nb d\nc d\na d\nd e\n";
        int algorithm = 0;
        bool show_transitive = true;

        DirectedGraph<int> relation;
        VertexLabels<Label> names;
        std::optional<HasseDiagram> diagram;
        StepHistory<int> trace;
        double elapsed_ms = 0;
        std::string topo_order;
        std::string message;
        bool message_is_error = false;

        std::vector<ImVec2> positions;
        Camera camera;
        bool fit_pending = true;
        std::optional<size_t> dragging;
        StepPlayer player;

        void say(const std::string& text, bool error);

        static Label number_label(const int& value) { return std::to_string(value); }

        static Label subset_label(const int& mask);

        template <class T>
        static DirectedGraph<int> from_order(const PartialOrder<T>& order, const std::function<Label(const T&)>& label, VertexLabels<Label>& names);
        void build_relation();

        bool drawable() const { return relation.get_vertex_count() <= DRAW_LIMIT; }

        void run();

        void layout();
        std::string labels_of(const MutableArraySequence<size_t>& vertices) const;

        void draw_source();
        void draw_algorithm();
        void draw_summary();

        std::optional<size_t> vertex_at(ImVec2 screen) const;
        void handle_mouse(bool hovered);
        bool on_cycle(size_t from, size_t to) const;
        void draw_canvas();
    public:
        explicit HassePanel(Registry registry) : algorithms(std::move(registry)) { build_relation(); }

        void draw();
};

#endif
