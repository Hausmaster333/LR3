#ifndef IENUMERATOR_H
#define IENUMERATOR_H

#include "ptr/shrd_ptr.h"
#include "ptr/unq_ptr.h"
#include <cstddef>
#include <stdexcept>
#include <utility>

// Общее состояние контейнера и его перечислителей: перечислитель видит, что контейнер
// изменился или удалён, и бросает исключение вместо чтения освобождённой памяти
struct IteratorState {
    bool alive = true;
    size_t version = 0;
};

template <class T>
class IEnumerator {
    public:
        virtual bool move_next() = 0; // Перейти к следующему элементу
        virtual const T& get_current() const = 0; // Текущий элемент
        virtual void reset() = 0; // Вернуться в начало
        virtual ~IEnumerator() = default;
};

template <class T>
class IEnumerable {
    public:
        virtual UnqPtr<IEnumerator<T>> get_enumerator() const = 0;
        virtual ~IEnumerable() = default;
};

// Обёртка, которая помнит, есть ли текущий элемент
template <class T>
class EnumeratorWrapper {
    private:
        UnqPtr<IEnumerator<T>> iter;
        bool has_current;
    public:
        EnumeratorWrapper(UnqPtr<IEnumerator<T>> iter) : iter(std::move(iter)), has_current(false) {}

        bool move_next() {
            has_current = iter->move_next();
            return has_current;
        }

        const T& get_current() const {
            if (!has_current) throw std::logic_error("Enumerator has no current item");
            return iter->get_current();
        }

        void reset() {
            iter->reset();
            has_current = false;
        }
};

#endif
