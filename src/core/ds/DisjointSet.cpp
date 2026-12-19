#include "DisjointSet.h"
#include <stdexcept>
#include <utility>

DisjointSet::DisjointSet(int n) : components_(n) {
    if (n < 0) throw std::invalid_argument("Negative set size");
    parent_.resize(n);
    rank_.resize(n);
    for (int i = 0; i < n; ++i) parent_[i] = i;
}

int DisjointSet::find(int x) {
    int& parent = parent_.at(x);
    if (parent != x) parent = find(parent);
    return parent;
}

bool DisjointSet::unite(int a, int b) {
    int rootA = find(a);
    int rootB = find(b);
    if (rootA == rootB) return false;
    if (rank_[rootA] < rank_[rootB]) std::swap(rootA, rootB);
    parent_[rootB] = rootA;
    if (rank_[rootA] == rank_[rootB]) ++rank_[rootA];
    --components_;
    return true;
}

bool DisjointSet::connected(int a, int b) { return find(a) == find(b); }
int DisjointSet::components() const { return components_; }
