#ifndef BIT_MATRIX_H
#define BIT_MATRIX_H

#include "core/dynamic_array.h"
#include <cstdint>

// Квадратная матрица бит, строка - массив 64-битных слов. Операции над строкой целиком
// обрабатывают 64 столбца за раз, отсюда O(n / 64) на строку.
class BitMatrix {
    private:
        size_t size;
        size_t words; // Слов в строке
        DynamicArray<std::uint64_t> bits;

        static size_t words_for(size_t size) { return (size + 63) / 64; }
        static size_t checked_total(size_t size); // size * words; слишком большая матрица - std::length_error
    public:
        explicit BitMatrix(size_t size);

        size_t get_size() const { return size; }
        size_t get_words() const { return words; }

        // get/set/row вызываются во внутренних циклах, поэтому определены прямо здесь
        bool get(size_t row, size_t column) const {
            return (bits.get(row * words + column / 64) >> (column % 64)) & 1u;
        }

        void set(size_t row, size_t column) {
            bits.get(row * words + column / 64) |= std::uint64_t(1) << (column % 64);
        }

        // Слова строки подряд; у матрицы 0 x 0 строк нет
        std::uint64_t* row(size_t index) { return &bits.get(index * words); }
        const std::uint64_t* row(size_t index) const { return &bits.get(index * words); }

        void merge_row(size_t target, size_t source); // row(target) |= row(source)
};

#endif
