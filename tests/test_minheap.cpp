#include <doctest/doctest.h>
#include "ds/MinHeap.h"

TEST_CASE("Indexed heap tracks IDs through decrease, extraction and reinsertion") {
    MinHeap<double> heap(6);
    for (int id = 0; id < 6; ++id) heap.push(id, 6 - id);
    heap.decreaseKey(0, 0.25);
    CHECK(heap.topId() == 0);
    CHECK(heap.topKey() == 0.25);
    CHECK(heap.pop() == 0);
    CHECK_FALSE(heap.contains(0));
    heap.push(0, 10);
    for (int id = 5; id >= 0; --id) CHECK(heap.pop() == id);
    CHECK(heap.empty());
}

TEST_CASE("Heap rejects duplicate IDs, key increases and empty extraction") {
    MinHeap<> heap(2);
    CHECK_THROWS_AS(heap.pop(), std::out_of_range);
    CHECK_THROWS_AS(heap.push(2, 1), std::out_of_range);
    heap.push(0, 2);
    CHECK_THROWS_AS(heap.push(0, 1), std::invalid_argument);
    CHECK_THROWS_AS(heap.decreaseKey(0, 3), std::invalid_argument);
    CHECK_THROWS_AS(heap.decreaseKey(1, 1), std::invalid_argument);
    CHECK(heap.size() == 1);
    CHECK(heap.topKey() == 2);
}
