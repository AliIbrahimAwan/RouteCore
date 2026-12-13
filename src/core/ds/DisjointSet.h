// Union-find with union by rank and path compression (used by Kruskal).
#pragma once
#include <vector>

class DisjointSet {
public:
    explicit DisjointSet(int n);
    int find(int x);                 // path compression
    bool unite(int a, int b);        // false if already in the same set
    bool connected(int a, int b);
    int components() const;

private:
    std::vector<int> parent_;
    std::vector<int> rank_;
    int components_ = 0;
};
