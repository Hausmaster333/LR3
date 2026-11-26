#include "queue/priority_queue.h"
#include <gtest/gtest.h>
#include <algorithm>
#include <random>
#include <string>
#include <vector>

TEST(PriorityQueue, DequeuesInPriorityOrder) {
    PriorityQueue<std::string, int> queue;
    queue.enqueue("c", 3);
    queue.enqueue("a", 1);
    queue.enqueue("b", 2);
    EXPECT_EQ(queue.get_count(), 3u);
    EXPECT_EQ(queue.peek_first(), "a");
    EXPECT_EQ(queue.dequeue(), "a");
    EXPECT_EQ(queue.dequeue(), "b");
    EXPECT_EQ(queue.dequeue(), "c");
    EXPECT_TRUE(queue.is_empty());
}

TEST(PriorityQueue, EmptyQueueThrows) {
    PriorityQueue<std::string, int> queue;
    EXPECT_THROW(queue.dequeue(), std::out_of_range);
    EXPECT_THROW(queue.peek_first(), std::out_of_range);
}

// Против сортировки: случайные приоритеты с повторами, кучи разной арности
TEST(PriorityQueue, MatchesSortingForAnyArity) {
    for (size_t arity : {2, 3, 4, 8}) {
        PriorityQueue<int, int> queue(arity);
        std::vector<int> priorities;
        std::mt19937 random(static_cast<unsigned>(arity));
        for (int item = 0; item < 2000; item++) {
            int priority = static_cast<int>(random() % 300);
            queue.enqueue(priority, priority);
            priorities.push_back(priority);
            if (item % 7 == 0) { // Вперемешку с выемками
                int smallest = *std::min_element(priorities.begin(), priorities.end());
                EXPECT_EQ(queue.dequeue(), smallest) << "arity " << arity;
                priorities.erase(std::find(priorities.begin(), priorities.end(), smallest));
            }
        }
        std::sort(priorities.begin(), priorities.end());
        for (int expected : priorities) EXPECT_EQ(queue.dequeue(), expected) << "arity " << arity;
        EXPECT_TRUE(queue.is_empty());
    }
}

// peek(i) - i-й элемент массива кучи: у узла i дети 2i+1 и 2i+2, родитель не больше детей
TEST(PriorityQueue, PeekShowsHeapArray) {
    PriorityQueue<int, int> queue(2);
    for (int priority : {5, 3, 8, 1}) queue.enqueue(priority * 10, priority);
    EXPECT_EQ(queue.peek(0), 10); // Наименьший приоритет 1 - в корне
    for (size_t index = 1; index < queue.get_count(); index++) {
        EXPECT_LE(queue.peek_priority((index - 1) / 2), queue.peek_priority(index));
    }
    EXPECT_EQ(queue.peek_last(), queue.peek(queue.get_count() - 1));
    EXPECT_THROW(queue.peek(4), std::out_of_range);
}

TEST(PriorityQueue, BadArityRejected) {
    EXPECT_THROW((PriorityQueue<int, int>(1)), std::invalid_argument);
}

// Через базовый Sequence: перечисление идёт по массиву кучи, map даёт обычную последовательность
TEST(PriorityQueue, WorksAsSequence) {
    PriorityQueue<int, int> queue;
    for (int item : {4, 2, 6}) queue.enqueue(item, item);
    const Sequence<int>& sequence = queue;

    EXPECT_EQ(sequence.get_count(), 3u);
    EXPECT_EQ(sequence.get_first(), 2); // Через базу доступно, но только чтение
    int sum = sequence.reduce([](const int& total, const int& item) { return total + item; }, 0);
    EXPECT_EQ(sum, 12);

    auto doubled = sequence.map([](const int& item) { return item * 2; });
    EXPECT_EQ(doubled->get_count(), 3u);
    EXPECT_EQ(doubled->get_first(), 4);
}

// Приоритеты-строки сравниваются по алфавиту: apple < fig < pear
TEST(PriorityQueue, StringPriorities) {
    PriorityQueue<int, std::string> queue(3);
    queue.enqueue(1, "pear");
    queue.enqueue(2, "apple");
    queue.enqueue(3, "fig");
    EXPECT_EQ(queue.dequeue(), 2);
    EXPECT_EQ(queue.dequeue(), 3);
    EXPECT_EQ(queue.dequeue(), 1);
}
