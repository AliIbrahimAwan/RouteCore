// Own circular-array FIFO queue that grows when full; one per router. Header-only template.
#pragma once
#include <vector>

template <typename T>
class Queue {
public:
    Queue();
    void enqueue(const T& item);
    T dequeue();                    // must not be empty
    const T& front() const;         // must not be empty
    bool empty() const;
    int size() const;
    void clear();

private:
    std::vector<T> buf_;
    int head_ = 0;
    int count_ = 0;
};
