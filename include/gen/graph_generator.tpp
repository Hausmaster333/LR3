#include "gen/graph_generator.h"
#include <cmath>
#include <random>
#include <stdexcept>
#include <utility>

// Случайные рёбра и вершины для generate: один генератор на весь граф, поэтому seed повторяем
template <class V, class W>
class GraphBuilder {
    private:
        Graph<V, W>& graph;
        const GeneratorParams& params;
        std::mt19937_64 random;
        std::uniform_real_distribution<double> weight_value;
        std::bernoulli_distribution negative;
    public:
        GraphBuilder(Graph<V, W>& graph, const GeneratorParams& params)
            : graph(graph), params(params), random(params.seed),
              weight_value(params.min_weight, params.max_weight), negative(params.negative_share) {}

        size_t below(size_t limit) { return std::uniform_int_distribution<size_t>(0, limit - 1)(random); }
        std::mt19937_64& engine() { return random; }

        void edge(size_t from, size_t to) {
            double weight = weight_value(random);
            if (negative(random)) weight = -std::fabs(weight);
            graph.add_edge(from, to, WeightTraits<W>::from_double(weight));
        }

        // Случайная пара разных вершин
        std::pair<size_t, size_t> pair() {
            size_t first = below(graph.get_vertex_count());
            size_t second = below(graph.get_vertex_count() - 1);
            if (second >= first) second++;
            return {first, second};
        }
};

template <class V, class W>
void generate(Graph<V, W>& graph, const GeneratorParams& params) {
    validate_generator_params(params);
    if (graph.get_vertex_count() != 0) throw std::invalid_argument("Generator needs an empty graph");

    size_t count = params.vertex_count;
    bool directed = graph.is_directed();
    if (params.topology == Topology::Complete
        && static_cast<double>(count) * (count - (count > 0)) > static_cast<double>(MAX_GENERATED_EDGES)) {
        throw std::invalid_argument("Complete graph is too large");
    }

    for (size_t vertex = 0; vertex < count; vertex++) graph.add_vertex(vertex_label<V>(vertex));
    GraphBuilder<V, W> build(graph, params);

    switch (params.topology) {
        case Topology::Random: {
            size_t edges = count < 2 ? 0 : generated_edge_count(params, directed);
            for (size_t edge = 0; edge < edges; edge++) {
                auto [from, to] = build.pair();
                build.edge(from, to);
            }
            break;
        }
        case Topology::Grid: {
            // Дуги вправо и вниз: у ориентированной сетки нет циклов
            size_t columns = grid_columns(count);
            for (size_t vertex = 0; vertex < count; vertex++) {
                if ((vertex + 1) % columns != 0 && vertex + 1 < count) build.edge(vertex, vertex + 1);
                if (vertex + columns < count) build.edge(vertex, vertex + columns);
            }
            break;
        }
        case Topology::Tree: {
            for (size_t vertex = 1; vertex < count; vertex++) build.edge(build.below(vertex), vertex);
            break;
        }
        case Topology::Dag: {
            // Дуги идут вперёд по случайной перестановке, поэтому циклов нет, а порядок индексов
            // с топологическим не совпадает
            size_t edges = count < 2 ? 0 : generated_edge_count(params, directed);
            DynamicArray<size_t> position(count);
            for (size_t vertex = 0; vertex < count; vertex++) position.get(vertex) = vertex;
            for (size_t vertex = count; vertex > 1; vertex--) {
                std::swap(position.get(vertex - 1), position.get(build.below(vertex)));
            }
            for (size_t edge = 0; edge < edges; edge++) {
                auto [first, second] = build.pair();
                if (first > second) std::swap(first, second);
                build.edge(position.get(first), position.get(second));
            }
            break;
        }
        case Topology::Complete: {
            for (size_t from = 0; from < count; from++) {
                for (size_t to = directed ? 0 : from + 1; to < count; to++) {
                    if (from != to) build.edge(from, to);
                }
            }
            break;
        }
        case Topology::ScaleFree: {
            // Барабаши-Альберт: новая вершина цепляется к k старым, чаще к тем, у кого рёбер больше.
            // Выбор конца случайного ребра и даёт вероятность, пропорциональную степени.
            size_t links = static_cast<size_t>(std::llround(params.average_degree / 2));
            if (links == 0) links = 1;
            size_t seed_size = links + 1 < count ? links + 1 : count;
            MutableArraySequence<size_t> endpoints;
            for (size_t from = 0; from < seed_size; from++) {
                for (size_t to = from + 1; to < seed_size; to++) {
                    build.edge(to, from);
                    endpoints.append(from).append(to);
                }
            }
            DynamicArray<size_t> chosen_by(count); // Защита от петель и двух рёбер к одной вершине
            for (size_t vertex = seed_size; vertex < count; vertex++) {
                chosen_by.get(vertex) = vertex + 1; // Свои концы уже в endpoints после первой связи
                for (size_t link = 0; link < links; link++) {
                    size_t target = endpoints.get(build.below(endpoints.get_count()));
                    for (int attempt = 0; attempt < 8 && chosen_by.get(target) == vertex + 1; attempt++) {
                        target = endpoints.get(build.below(endpoints.get_count()));
                    }
                    if (chosen_by.get(target) == vertex + 1) continue;
                    chosen_by.get(target) = vertex + 1;
                    build.edge(vertex, target);
                    endpoints.append(vertex).append(target);
                }
            }
            break;
        }
    }
}
