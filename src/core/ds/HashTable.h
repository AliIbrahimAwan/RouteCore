// Own separate-chaining hash table (used as IP string -> NodeRef), rehash at load 0.75. Header-only template.
#pragma once
#include <cstddef>
#include <utility>
#include <vector>

template <typename K, typename V>
class HashTable {
public:
    HashTable();
    void put(const K& key, const V& value);   // inserts or overwrites
    bool get(const K& key, V& out) const;     // false if missing
    bool contains(const K& key) const;
    bool erase(const K& key);                 // false if missing
    int size() const;
    void clear();

private:
    std::size_t hashOf(const K& key) const;   // write your own string hash (e.g. djb2)
    void rehash();

    std::vector<std::vector<std::pair<K, V>>> buckets_;
    int size_ = 0;
};
