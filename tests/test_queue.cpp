#include <doctest/doctest.h>
#include "ds/Queue.h"
#include <string>

TEST_CASE("FIFO order survives wrapped growth and multiple resizes") {
    Queue<int> queue;
    for (int i = 0; i < 8; ++i) queue.enqueue(i);
    for (int i = 0; i < 5; ++i) CHECK(queue.dequeue() == i);
    for (int i = 8; i < 205; ++i) queue.enqueue(i);
    CHECK(queue.size() == 200);
    CHECK(queue.front() == 5);
    for (int i = 5; i < 205; ++i) CHECK(queue.dequeue() == i);
    CHECK(queue.empty());
}

TEST_CASE("Queue handles empty access, copying, clear and reuse") {
    Queue<std::string> queue;
    CHECK_THROWS_AS(queue.front(), std::underflow_error);
    CHECK_THROWS_AS(queue.dequeue(), std::underflow_error);
    for (int i = 0; i < 8; ++i) queue.enqueue(std::to_string(i));
    queue.enqueue(queue.front());
    auto copy = queue;
    queue.clear();
    CHECK(queue.size() == 0);
    queue.enqueue("new");
    CHECK(queue.dequeue() == "new");
    for (int i = 0; i < 8; ++i) CHECK(copy.dequeue() == std::to_string(i));
    CHECK(copy.dequeue() == "0");
}
