// Own indexed binary min-heap with decreaseKey (Dijkstra, Prim). Header-only template: define methods here.
#pragma once
#include <vector>
#include <stdexcept>
#include <utility>

template <typename Key = int>
class MinHeap {
public:
    explicit MinHeap(int capacity) {
        if (capacity < 0) throw std::invalid_argument("Negative heap capacity");
        pos_.assign(capacity, -1);
        key_.resize(capacity);
    }

    bool empty() const { return heap_.empty(); }
    int size() const { return static_cast<int>(heap_.size()); }
    bool contains(int id) const {
        return id >= 0 && id < static_cast<int>(pos_.size()) && pos_[id] >= 0;
    }

    void push(int id, Key key) {
        if (contains(id)) throw std::invalid_argument("Duplicate heap ID");
        key_.at(id) = key;
        heap_.push_back(id);
        pos_[id] = size() - 1;
        rise(pos_[id]);
    }

    void decreaseKey(int id, Key key) {
        if (!contains(id) || key > key_[id]) throw std::invalid_argument("Invalid decrease");
        key_[id] = key;
        rise(pos_[id]);
    }

    int topId() const { return heap_.at(0); }
    Key topKey() const { return key_[topId()]; }

    int pop() {
        const int id = topId();
        exchange(0, size() - 1);
        heap_.pop_back();
        pos_[id] = -1;
        int parent = 0;
        while (2 * parent + 1 < size()) {
            int child = 2 * parent + 1;
            if (child + 1 < size() && smaller(child + 1, child)) ++child;
            if (!smaller(child, parent)) break;
            exchange(child, parent);
            parent = child;
        }
        return id;
    }

private:
    bool smaller(int a, int b) const { return key_[heap_[a]] < key_[heap_[b]]; }

    void exchange(int a, int b) {
        std::swap(heap_[a], heap_[b]);
        pos_[heap_[a]] = a;
        pos_[heap_[b]] = b;
    }

    void rise(int child) {
        while (child > 0) {
            const int parent = (child - 1) / 2;
            if (!smaller(child, parent)) break;
            exchange(child, parent);
            child = parent;
        }
    }

    std::vector<int> heap_;   // heap order, holds ids
    std::vector<int> pos_;    // pos_[id] = index in heap_, or -1
    std::vector<Key> key_;    // key_[id]
};
