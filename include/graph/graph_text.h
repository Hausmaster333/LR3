#ifndef GRAPH_TEXT_H
#define GRAPH_TEXT_H

#include "graph/graph.h"
#include "graph/vertex_labels.h"
#include <string>

// Граф как текст:
//   a b 5   - ребро a -> b с весом 5
//   a b     - вес 1
//   c       - отдельная вершина
//   # ...   - комментарий

int split_graph_line(const std::string& line, std::string (&words)[3]);

template <class W>
void parse_graph(const std::string& text, Graph<W>& graph, VertexLabels<std::string>& labels);

template <class W>
std::string format_graph(const Graph<W>& graph, const VertexLabels<std::string>& labels);

#include "graph/graph_text.tpp"

#endif
