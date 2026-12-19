// Separate chaining for IP addresses and integer IDs.
#pragma once
#include <cstddef>
#include <type_traits>
#include <utility>
#include <vector>

template <typename K, typename V>
class HashTable {
    using Bucket = std::vector<std::pair<K, V>>;

public:
    HashTable() : buckets_(8) {}

    void put(const K& key, const V& value) {
        const auto hash = hashOf(key);
        for (auto& entry : buckets_[hash % buckets_.size()]) {
            if (entry.first == key) {
                entry.second = value;
                return;
            }
        }
        if ((size_ + 1) * 4 >= buckets_.size() * 3) rehash();
        buckets_[hash % buckets_.size()].emplace_back(key, value);
        ++size_;
    }

    bool get(const K& key, V& out) const {
        const V* value = find(key);
        if (!value) return false;
        out = *value;
        return true;
    }

    bool contains(const K& key) const { return find(key) != nullptr; }

    bool erase(const K& key) {
        auto& bucket = buckets_[hashOf(key) % buckets_.size()];
        for (auto it = bucket.begin(); it != bucket.end(); ++it) {
            if (it->first == key) {
                bucket.erase(it);
                --size_;
                return true;
            }
        }
        return false;
    }

    int size() const { return static_cast<int>(size_); }

    void clear() {
        for (auto& bucket : buckets_) bucket.clear();
        size_ = 0;
    }

private:
    static std::size_t hashOf(const K& key) {
        if constexpr (std::is_integral_v<K>) {
            return static_cast<std::size_t>(key);
        } else {
            // djb2 on unsigned bytes
            std::size_t hash = 5381;
            for (unsigned char byte : key) hash = hash * 33 + byte;
            return hash;
        }
    }

    const V* find(const K& key) const {
        for (const auto& entry : buckets_[hashOf(key) % buckets_.size()])
            if (entry.first == key) return &entry.second;
        return nullptr;
    }

    void rehash() {
        std::vector<Bucket> larger(buckets_.size() * 2);
        for (const auto& bucket : buckets_)
            for (const auto& entry : bucket)
                larger[hashOf(entry.first) % larger.size()].push_back(entry);
        buckets_.swap(larger);
    }

    std::vector<Bucket> buckets_;
    std::size_t size_ = 0;
};
