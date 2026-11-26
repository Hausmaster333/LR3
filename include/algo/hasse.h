#ifndef HASSE_H
#define HASSE_H

#include "algo/topological_sort.h"
#include "graph/bit_matrix.h"

// Диаграмма Хассе: только дуги покрытия a -> b (a < b и между ними ничего нет).
// Вход - граф отношения: дуга a -> b значит a ≤ b. Он может быть как полным отношением,
// так и любыми порождающими парами: порядок - их транзитивное замыкание. Петли (a ≤ a) не мешают.
template <class V>
struct HasseDiagram {
    DirectedGraph<V, int> covers; // Те же вершины в том же порядке, что во входном графе
    MutableArraySequence<size_t> level; // Длина самой длинной цепочки от минимального элемента
    MutableArraySequence<size_t> minimal;
    MutableArraySequence<size_t> maximal;
    MutableArraySequence<size_t> cycle; // Непусто - пары противоречат антисимметричности

    bool is_valid() const { return cycle.get_count() == 0; }
};

// Редукция обходами: для каждой a помечаем всё, что достижимо из её последователей,
// дуга a -> c лишняя, если c помечена. O(V·(V + E)), доп. память O(V).
template <class V, class W>
HasseDiagram<V> hasse_dfs(const DirectedGraph<V, W>& relation, Trace<int>* trace = nullptr);

// Та же идея на строках бит: reach[u] - всё, что выше u, считается в обратном топологическом
// порядке через OR строк. Дуга a -> c лишняя, если c выше другого последователя a.
// O(V·E / 64) по времени, V² бит памяти.
template <class V, class W>
HasseDiagram<V> hasse_bitset(const DirectedGraph<V, W>& relation, Trace<int>* trace = nullptr);

#include "algo/hasse.tpp"

#endif
