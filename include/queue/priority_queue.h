#ifndef PRIORITY_QUEUE_H
#define PRIORITY_QUEUE_H

#include "core/sequence.h"
#include <cstddef>
#include <stdexcept>

// Очередь с приоритетами на d-арной куче: первым выходит элемент с наименьшим приоритетом.
// Наследник Sequence<T> по условию М-3.4: элементы перечисляются в порядке массива кучи.
//
// Get/GetFirst/GetLast из условия скрыты (private) и используются только в Peek*.
// Но private в наследнике не защищает виртуальный метод от вызова через Sequence<T>&,
// поэтому всё, что могло бы сломать кучу, ведёт в Enqueue: добавление из базового Sequence
// (sys_append) кладёт элемент с приоритетом K(). Вставки по индексу и удаления в базовом
// Sequence нет, так что скрывать их не нужно.
template <class T, class K>
class PriorityQueue : public Sequence<T> {
    private:
        struct Entry {
            T item;
            K priority;
        };

        // Перечисляет элементы, пропуская приоритеты
        class ItemEnumerator : public IEnumerator<T> {
            private:
                UnqPtr<IEnumerator<Entry>> entries;
            public:
                explicit ItemEnumerator(UnqPtr<IEnumerator<Entry>> entries) : entries(std::move(entries)) {}

                bool move_next() override { return entries->move_next(); }
                const T& get_current() const override { return entries->get_current().item; }
                void reset() override { entries->reset(); }
        };

        MutableArraySequence<Entry> heap;
        size_t arity;

        void sift_up(size_t index);
        void sift_down(size_t index);

        const T& get(size_t index) const { return heap.get(index).item; }
        const T& get_first() const override { return heap.get_first().item; }
        const T& get_last() const override { return heap.get_last().item; }
        std::optional<T> try_get_first() const override;
        std::optional<T> try_get_last() const override;
    protected:
        void sys_append(const T& item) override { enqueue(item, K()); }

        // map/where дают обычную последовательность: приоритеты к новым элементам не перенести
        UnqPtr<Sequence<T>> CreateEmpty() const override {
            return UnqPtr<MutableArraySequence<T>>::make();
        }
    public:
        explicit PriorityQueue(size_t arity = 2);

        void enqueue(const T& item, const K& priority);
        T dequeue(); // Элемент с наименьшим приоритетом; пустая очередь - std::out_of_range

        const T& peek(size_t index) const { return get(index); } // index-й в массиве кучи
        const T& peek_first() const { return get_first(); }
        const T& peek_last() const { return get_last(); }
        const K& peek_priority(size_t index) const { return heap.get(index).priority; }

        size_t get_count() const override { return heap.get_count(); }
        bool is_empty() const { return heap.get_count() == 0; }
        size_t get_arity() const { return arity; }

        UnqPtr<IEnumerator<T>> get_enumerator() const override {
            return UnqPtr<ItemEnumerator>::make(heap.get_enumerator());
        }
};

#include "queue/priority_queue.tpp"

#endif
