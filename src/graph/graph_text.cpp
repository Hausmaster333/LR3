#include "graph/graph_text.h"
#include <stdexcept>

static bool is_blank(char symbol) {
    return symbol == ' ' || symbol == '\t' || symbol == '\r';
}

int split_graph_line(const std::string& line, std::string (&words)[3]) {
    int count = 0;
    size_t position = 0;
    while (position < line.size() && line[position] != '#') {
        if (is_blank(line[position])) {
            position++;
            continue;
        }
        size_t end = position;
        while (end < line.size() && !is_blank(line[end]) && line[end] != '#') end++;
        if (count == 3) throw std::invalid_argument("too many words");
        words[count++] = line.substr(position, end - position);
        position = end;
    }
    return count;
}
