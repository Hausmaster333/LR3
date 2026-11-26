#ifndef TRACE_H
#define TRACE_H

#include "core/sequence.h"
#include <cstddef>
#include <optional>

// Шаги алгоритма для пошагового показа в GUI. Алгоритм пишет их, только если журнал передан:
// в бенчмарке передаётся nullptr и запись ничего не стоит.
enum class StepKind {
    Push, // vertex попал в очередь с приоритетом priority
    Pop, // vertex вынут из очереди
    Visit, // vertex стал текущим (вход в обход, фиксация расстояния)
    Relax, // дуга vertex -> target улучшила метку target до priority / уменьшила входящую степень
    Skip, // дуга проверена, расстояние до target осталось прежним
    Done, // vertex обработан окончательно (вышел в ответ, обход завершён)
    Keep, // дуга vertex -> target вошла в диаграмму Хассе
    Drop, // дуга vertex -> target транзитивная и выброшена
};

// K - тип приоритета: вес у путей, метка вершины у топосортировки
template <class K>
struct TraceStep {
    StepKind kind = StepKind::Visit;
    size_t vertex = 0;
    size_t target = 0;
    K priority = K();
    std::optional<K> edge_weight;
};

template <class K>
using Trace = MutableArraySequence<TraceStep<K>>;

template <class K>
void record(Trace<K>* trace, StepKind kind, size_t vertex, size_t target = 0, const K& priority = K(),
            const K* edge_weight = nullptr) {
    if (trace != nullptr) trace->append(TraceStep<K>{kind, vertex, target, priority, edge_weight ? std::optional<K>(*edge_weight) : std::nullopt});
}

#endif
