#include "graph/bit_matrix.h"
#include <stdexcept>

size_t BitMatrix::checked_total(size_t size) {
    size_t words = words_for(size);
    if (words != 0 && size > static_cast<size_t>(-1) / 8 / words) throw std::length_error("Bit matrix is too large");
    return size * words;
}

BitMatrix::BitMatrix(size_t size) : size(size), words(words_for(size)), bits(checked_total(size)) {}

void BitMatrix::merge_row(size_t target, size_t source) {
    std::uint64_t* into = row(target);
    const std::uint64_t* from = row(source);
    for (size_t word = 0; word < words; word++) into[word] |= from[word];
}
