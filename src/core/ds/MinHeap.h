// Own indexed binary min-heap with decreaseKey (Dijkstra, Prim). Header-only template: define methods here.
#pragma once
#include <vector>

template <typename Key = int>
class MinHeap {
public:
    explicit MinHeap(int idCapacity);      // ids must be in [0, idCapacity)

    bool empty() const;
    int size() const;
    bool contains(int id) const;

    void push(int id, Key key);            // id must not already be in the heap
    void decreaseKey(int id, Key newKey);  // newKey must be <= current key
    int topId() const;
    Key topKey() const;
    int pop();                             // removes and returns the id with the smallest key

private:
    std::vector<int> heap_;   // heap order, holds ids
    std::vector<int> pos_;    // pos_[id] = index in heap_, or -1
    std::vector<Key> key_;    // key_[id]
};
