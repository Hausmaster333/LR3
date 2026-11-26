#ifndef SEQUENCE_H
#define SEQUENCE_H

#include "core/dynamic_array.h"
#include <cstddef>
#include <optional>

// Последовательность из ДЗ-1. Здесь только массивная ветка: графу и очереди нужны
// доступ по индексу за O(1) и дописывание в конец за амортизированное O(1).
template <class T>
class Sequence {
    protected:
        virtual void sys_append(const T& item) = 0;
        virtual UnqPtr<Sequence<T>> CreateEmpty() const = 0;
    public:
        virtual const T& get_first() const = 0;
        virtual const T& get_last() const = 0;
        virtual std::optional<T> try_get_first() const = 0;
        virtual std::optional<T> try_get_last() const = 0;
        virtual size_t get_count() const = 0;

        UnqPtr<Sequence<T>> get_sub_sequence(size_t start, size_t end) const;
        UnqPtr<Sequence<T>> concat(const Sequence<T>& other) const;
        UnqPtr<Sequence<T>> map(T (*func)(const T& elem)) const;
        UnqPtr<Sequence<T>> where(bool (*predicate)(const T& elem)) const;
        T reduce(T (*func)(const T& accumulator, const T& current), const T& initial_elem) const;
        UnqPtr<Sequence<T>> slice(std::ptrdiff_t index, std::ptrdiff_t count) const;
        UnqPtr<Sequence<T>> slice(std::ptrdiff_t index, std::ptrdiff_t count, const Sequence<T>& replace_seq) const;

        virtual UnqPtr<IEnumerator<T>> get_enumerator() const = 0;
        virtual ~Sequence() = default;
};

template <class T>
class ArraySequence : public Sequence<T> {
    protected:
        DynamicArray<T> array; // Ёмкость растёт удвоением, занято первые count ячеек
        size_t count;

        void sys_append(const T& item) override;
        void sys_prepend(const T& item);
        void sys_insert_at(const T& item, size_t index);
        void grow_if_full();
    public:
        ArraySequence();
        ArraySequence(const T* items, size_t count);
        ArraySequence(const ArraySequence<T>& other);
        ArraySequence(ArraySequence<T>&& other);
        ArraySequence<T>& operator=(const ArraySequence<T>& other);
        ArraySequence<T>& operator=(ArraySequence<T>&& other) noexcept;

        const T& get_first() const override;
        const T& get_last() const override;
        const T& get(size_t index) const;
        std::optional<T> try_get_first() const override;
        std::optional<T> try_get_last() const override;
        std::optional<T> try_get(size_t index) const;
        size_t get_count() const override;
        UnqPtr<IEnumerator<T>> get_enumerator() const override;
};

// Изменяемая последовательность на массиве. Методы изменения возвращают *this для цепочек.
template <class T>
class MutableArraySequence : public ArraySequence<T> {
    protected:
        UnqPtr<Sequence<T>> CreateEmpty() const override {
            return UnqPtr<MutableArraySequence<T>>::make();
        }
    public:
        using ArraySequence<T>::ArraySequence;
        using ArraySequence<T>::get;

        MutableArraySequence<T>& append(const T& item);
        MutableArraySequence<T>& prepend(const T& item);
        MutableArraySequence<T>& insert_at(const T& item, size_t index);

        T& get(size_t index); // Элемент для изменения на месте, например список дуг вершины
        void set(size_t index, const T& item);
        void remove_last();
};

#include "core/sequence.tpp"

#endif
