// Stable merge sort for Kruskal. Each merge reuses the same scratch buffer.
#pragma once
#include <cstddef>
#include <utility>
#include <vector>

namespace sorting_detail {
template <typename T, typename Less>
void sortRange(std::vector<T>& values, std::size_t begin, std::size_t end,
               Less& less, std::vector<T>& buffer) {
    if (end - begin < 2) return;
    const auto mid = begin + (end - begin) / 2;
    sortRange(values, begin, mid, less, buffer);
    sortRange(values, mid, end, less, buffer);

    buffer.clear();
    auto left = begin;
    auto right = mid;
    while (left < mid || right < end) {
        // Take the left element on ties to retain the original order.
        if (left == mid || (right < end && less(values[right], values[left])))
            buffer.push_back(std::move(values[right++]));
        else
            buffer.push_back(std::move(values[left++]));
    }
    for (auto& item : buffer) values[begin++] = std::move(item);
}
} // namespace sorting_detail

template <typename T, typename Less>
void mergeSort(std::vector<T>& values, Less less) {
    std::vector<T> buffer;
    buffer.reserve(values.size());
    sorting_detail::sortRange(values, 0, values.size(), less, buffer);
}
