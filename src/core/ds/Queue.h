// Circular FIFO. Empty slots hold no packets or payload buffers.
#pragma once
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

template <typename T>
class Queue {
public:
    Queue() = default;

    void enqueue(const T& item) {
        if (count_ == buf_.size()) {
            std::vector<std::optional<T>> larger(empty() ? 8 : 2 * count_);
            // Copy the new item first in case the caller passed front().
            larger[count_].emplace(item);
            for (std::size_t i = 0; i < count_; ++i)
                larger[i].emplace(std::move_if_noexcept(*buf_[(head_ + i) % buf_.size()]));
            buf_.swap(larger);
            head_ = 0;
        } else {
            buf_[(head_ + count_) % buf_.size()].emplace(item);
        }
        ++count_;
    }

    T dequeue() {
        if (empty()) throw std::underflow_error("Cannot dequeue from an empty queue");
        T item = std::move_if_noexcept(*buf_[head_]);
        buf_[head_].reset();
        head_ = (head_ + 1) % buf_.size();
        --count_;
        return item;
    }

    const T& front() const {
        if (empty()) throw std::underflow_error("Empty queue has no front");
        return *buf_[head_];
    }

    bool empty() const { return count_ == 0; }
    int size() const { return static_cast<int>(count_); }

    void clear() {
        buf_.clear();
        head_ = 0;
        count_ = 0;
    }

private:
    std::vector<std::optional<T>> buf_;
    std::size_t head_ = 0;
    std::size_t count_ = 0;
};
