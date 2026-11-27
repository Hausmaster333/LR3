#ifndef REGISTRY_H
#define REGISTRY_H

#include <functional>
#include <stdexcept>
#include <string>

#include "algo/algorithm_step.h"
#include "graph/graph.h"

template <class W> struct PathResult;
struct TopoResult;
struct HasseDiagram;

template <class Entry>
class AlgorithmList {
    private:
        MutableArraySequence<Entry> entries;
    public:
        void add(const Entry& entry) {
            if (entry.name.empty() || !entry.run) {
                throw std::invalid_argument("Algorithm requires a name and a function");
            }
            for (const auto& existing : *this) {
                if (existing.name == entry.name) throw std::invalid_argument("Duplicate algorithm: " + entry.name);
            }
            entries.append(entry);
        }

        size_t size() const { return entries.get_count(); }
        const Entry& operator[](size_t index) const { return entries.get(index); }
        const Entry* begin() const { return size() ? &entries.get_first() : nullptr; }
        const Entry* end() const { return size() ? &entries.get_last() + 1 : nullptr; }
};

template <class V, class W>
struct AlgorithmRegistry {
    struct PathAlgorithm {
        std::string name;
        std::function<PathResult<W>(const Graph<W>& graph, size_t source, const StepHandler<W>& on_step)> run;
        size_t queue_arity = 0;
        bool limit_benchmark_size = false;
    };

    struct TopoAlgorithm {
        std::string name;
        std::function<TopoResult(const DirectedGraph<W>& graph, const std::function<V(size_t)>& priority, const StepHandler<V>& on_step)> run;
        size_t queue_arity = 0;
        bool show_in_degrees = false;
    };

    struct HasseAlgorithm {
        std::string name;
        std::function<HasseDiagram(const DirectedGraph<W>& relation, const StepHandler<int>& on_step)> run;
    };

    AlgorithmList<PathAlgorithm> paths;
    AlgorithmList<TopoAlgorithm> topo_sorts;
    AlgorithmList<HasseAlgorithm> hasse;
};

#endif
