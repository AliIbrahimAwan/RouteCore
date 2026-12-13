// Own sorting routine (merge sort) for Kruskal's edge list. Header-only: write the definition here.
#pragma once
#include <vector>

// Sorts v in ascending order according to less(a, b). Must be stable and O(n log n).
template <typename T, typename Less>
void mergeSort(std::vector<T>& v, Less less);
