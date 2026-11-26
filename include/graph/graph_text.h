#ifndef GRAPH_TEXT_H
#define GRAPH_TEXT_H

#include "graph/graph.h"
#include <string>

// Граф как текст, по строке на ребро:
//   a b 5   - ребро a -> b с весом 5 (вершины создаются при первом упоминании)
//   a b     - вес 1
//   c       - отдельная вершина
//   # ...   - комментарий

// Слова строки до комментария (не больше трёх, иначе std::invalid_argument); возвращает их число
int split_graph_line(const std::string& line, std::string (&words)[3]);

// Добавляет в граф всё из текста. Ошибка - std::invalid_argument с номером строки;
// строки до ошибки уже добавлены, поэтому разбирать лучше в новый граф.
template <class W>
void parse_graph(const std::string& text, Graph<std::string, W>& graph);

// Обратно в текст; ребро неориентированного графа пишется один раз
template <class W>
std::string format_graph(const Graph<std::string, W>& graph);

#include "graph/graph_text.tpp"

#endif
