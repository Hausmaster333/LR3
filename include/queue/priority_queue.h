#ifndef PRIORITY_QUEUE_H
#define PRIORITY_QUEUE_H

#include "core/sequence.h"
#include <cstddef>
#include <stdexcept>

template <class T, class K>
class PriorityQueue : public Sequence<T> {
    private:
        struct Entry {
            T item;
            K priority;
        };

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

        UnqPtr<Sequence<T>> CreateEmpty() const override {
            return UnqPtr<MutableArraySequence<T>>::make();
        }
    public:
        explicit PriorityQueue(size_t arity = 2);

        void enqueue(const T& item, const K& priority);
        T dequeue();

        const T& peek(size_t index) const { return get(index); }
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
