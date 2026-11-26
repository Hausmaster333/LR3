#include "graph/graph_text.h"
#include <stdexcept>

template <class W>
size_t vertex_by_label(Graph<std::string, W>& graph, const std::string& label) {
    std::optional<size_t> vertex = graph.find_vertex(label);
    return vertex ? *vertex : graph.add_vertex(label);
}

template <class W>
void parse_graph(const std::string& text, Graph<std::string, W>& graph) {
    size_t line_begin = 0;
    int line_number = 0;
    while (line_begin <= text.size()) {
        size_t line_end = text.find('\n', line_begin);
        if (line_end == std::string::npos) line_end = text.size();
        std::string line = text.substr(line_begin, line_end - line_begin);
        line_begin = line_end + 1;
        line_number++;

        try {
            std::string words[3];
            int count = split_graph_line(line, words);
            if (count == 0) continue;

            size_t from = vertex_by_label(graph, words[0]);
            if (count == 1) continue;

            W weight = count == 3 ? WeightTraits<W>::parse(words[2]) : WeightTraits<W>::from_double(1);
            graph.add_edge(from, vertex_by_label(graph, words[1]), weight);
        } catch (const std::exception& error) {
            throw std::invalid_argument("Line " + std::to_string(line_number) + ": " + error.what());
        }
    }
}

template <class W>
std::string format_graph(const Graph<std::string, W>& graph) {
    std::string text;
    DynamicArray<bool> mentioned(graph.get_vertex_count());
    for (size_t vertex = 0; vertex < graph.get_vertex_count(); vertex++) {
        for (const auto& arc : graph.outgoing_edges(vertex)) {
            mentioned.get(vertex) = true;
            mentioned.get(arc.to) = true;
            if (!graph.is_directed() && arc.to < vertex) continue;
            text += graph.get_label(vertex) + " " + graph.get_label(arc.to) + " "
                  + WeightTraits<W>::to_string(arc.weight) + "\n";
        }
    }
    // Вершины без рёбер иначе потерялись бы
    for (size_t vertex = 0; vertex < graph.get_vertex_count(); vertex++) {
        if (!mentioned.get(vertex)) text += graph.get_label(vertex) + "\n";
    }
    return text;
}
