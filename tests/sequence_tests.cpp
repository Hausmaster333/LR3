#include "core/sequence.h"
#include <gtest/gtest.h>
#include <string>

namespace {
    template <class T>
    MutableArraySequence<T> sequence_of(std::initializer_list<T> items) {
        MutableArraySequence<T> sequence;
        for (const T& item : items) sequence.append(item);
        return sequence;
    }

    // Последовательность содержит ровно эти элементы в этом порядке
    template <class T>
    void expect_items(const Sequence<T>& sequence, std::initializer_list<T> expected) {
        ASSERT_EQ(sequence.get_count(), expected.size());
        EnumeratorWrapper<T> iter(sequence.get_enumerator());
        for (const T& item : expected) {
            ASSERT_TRUE(iter.move_next());
            EXPECT_EQ(iter.get_current(), item);
        }
        EXPECT_FALSE(iter.move_next());
    }
}

TEST(MutableArraySequence, AppendPrependInsert) {
    MutableArraySequence<int> sequence;
    sequence.append(2);
    sequence.append(4);
    sequence.prepend(1);
    sequence.insert_at(3, 2); // Значение 3 на позицию 2
    expect_items<int>(sequence, {1, 2, 3, 4});
    EXPECT_EQ(sequence.get_first(), 1);
    EXPECT_EQ(sequence.get_last(), 4);
    EXPECT_THROW(sequence.insert_at(9, 6), std::out_of_range);
}

// append и prepend возвращают саму последовательность, чтобы вызовы шли цепочкой
TEST(MutableArraySequence, CallsChain) {
    MutableArraySequence<int> sequence;
    sequence.append(2).prepend(1).insert_at(3, 2);
    expect_items<int>(sequence, {1, 2, 3});
}

TEST(MutableArraySequence, SetAndMutableGet) {
    auto sequence = sequence_of<int>({1, 2, 3});
    sequence.set(1, 20);
    sequence.get(2) += 30;
    expect_items<int>(sequence, {1, 20, 33});
    EXPECT_THROW(sequence.set(3, 0), std::out_of_range);
    EXPECT_THROW(sequence.get(3), std::out_of_range);
}

TEST(MutableArraySequence, RemoveLast) {
    auto sequence = sequence_of<std::string>({"a", "b"});
    sequence.remove_last();
    expect_items<std::string>(sequence, {"a"});
    sequence.remove_last();
    EXPECT_EQ(sequence.get_count(), 0u);
}

TEST(MutableArraySequence, EmptySequenceThrows) {
    MutableArraySequence<std::string> sequence;
    EXPECT_THROW(sequence.remove_last(), std::out_of_range);
    EXPECT_THROW(sequence.get_first(), std::out_of_range);
    EXPECT_FALSE(sequence.try_get_last().has_value());
}

// Растущий массив вложенных последовательностей: внутренние должны переехать, а не потеряться
TEST(MutableArraySequence, NestedSequencesSurviveGrowth) {
    MutableArraySequence<MutableArraySequence<int>> lists;
    for (int list = 0; list < 100; list++) {
        lists.append(MutableArraySequence<int>());
        lists.get(list).append(list).append(list * 2);
    }
    for (int list = 0; list < 100; list++) {
        ASSERT_EQ(lists.get(list).get_count(), 2u);
        EXPECT_EQ(lists.get(list).get(1), list * 2);
    }
}

TEST(MutableArraySequence, CopyIsIndependent) {
    auto original = sequence_of<int>({1, 2, 3});
    MutableArraySequence<int> copy = original;
    copy.set(0, 100);
    EXPECT_EQ(original.get(0), 1);
}

TEST(MutableArraySequence, MoveEmptiesSource) {
    auto original = sequence_of<int>({1, 2, 3});
    MutableArraySequence<int> moved = std::move(original);
    expect_items<int>(moved, {1, 2, 3});
    EXPECT_EQ(original.get_count(), 0u);

    original.append(7); // Перемещённым можно пользоваться дальше
    expect_items<int>(original, {7});
}

TEST(MutableArraySequence, CopyAndMoveAssignment) {
    auto source = sequence_of<int>({1, 2, 3});
    auto target = sequence_of<int>({100});
    target = source;
    expect_items<int>(target, {1, 2, 3});

    target = sequence_of<int>({100});
    target = std::move(source);
    expect_items<int>(target, {1, 2, 3});
    EXPECT_EQ(source.get_count(), 0u);
}

TEST(MutableArraySequence, EnumeratorInvalidatedByChange) {
    auto sequence = sequence_of<int>({1, 2, 3});
    auto iter = sequence.get_enumerator();
    ASSERT_TRUE(iter->move_next());
    sequence.append(4);
    EXPECT_THROW(iter->move_next(), std::logic_error);
}

TEST(MutableArraySequence, EnumeratorOutlivesSequence) {
    UnqPtr<IEnumerator<int>> iter;
    {
        auto sequence = sequence_of<int>({1});
        iter = sequence.get_enumerator();
    }
    EXPECT_THROW(iter->move_next(), std::logic_error);
}

TEST(Sequence, MapWhereReduce) {
    auto sequence = sequence_of<int>({1, 2, 3, 4});
    expect_items<int>(*sequence.map([](const int& x) { return x * 10; }), {10, 20, 30, 40});
    expect_items<int>(*sequence.where([](const int& x) { return x % 2 == 0; }), {2, 4});
    EXPECT_EQ(sequence.reduce([](const int& sum, const int& x) { return sum + x; }, 0), 10);
}

TEST(Sequence, SubSequenceSliceConcat) {
    auto sequence = sequence_of<int>({1, 2, 3, 4});
    expect_items<int>(*sequence.get_sub_sequence(1, 2), {2, 3}); // Индексы 1..2 включительно
    expect_items<int>(*sequence.slice(-3, 2), {1, 4});           // С индекса -3 (то есть 1) убрать 2 элемента
    auto tail = sequence_of<int>({5});
    expect_items<int>(*sequence.concat(tail), {1, 2, 3, 4, 5});
}
