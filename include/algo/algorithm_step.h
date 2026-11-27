#ifndef ALGORITHM_STEP_H
#define ALGORITHM_STEP_H

#include <functional>
#include <cstddef>
#include <optional>

enum class StepKind {
    Push, // vertex попал в очередь с приоритетом priority
    Pop, // vertex вынут из очереди
    Visit, // vertex стал текущим (вход в обход, фиксация расстояния)
    Relax, // дуга vertex -> target улучшила метку target до priority / уменьшила входящую степень
    Skip, // дуга проверена, расстояние до target осталось прежним
    Done, // Обработка vertex завершена
    AppendToOrder, // vertex добавлен в конец топологического порядка
    Keep, // дуга vertex -> target вошла в диаграмму Хассе
    Drop, // дуга vertex -> target транзитивная и выброшена
};

template <class K>
struct AlgorithmStep {
    StepKind kind = StepKind::Visit;
    size_t vertex = 0;
    size_t target = 0;
    K priority = K();
    std::optional<K> edge_weight;
};

template <class K>
using StepHandler = std::function<void(const AlgorithmStep<K>&)>;

template <class K>
void emit_step(const StepHandler<K>& on_step, StepKind kind, size_t vertex, size_t target = 0,
               const K& priority = K(), const K* edge_weight = nullptr) {
    if (on_step) on_step({kind, vertex, target, priority, edge_weight ? std::optional<K>(*edge_weight) : std::nullopt});
}

#endif
