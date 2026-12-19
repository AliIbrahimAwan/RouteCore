#include <doctest/doctest.h>
#include "ds/DisjointSet.h"
#include <stdexcept>

TEST_CASE("Union by rank joins trees and counts each component once") {
    DisjointSet sets(8);
    CHECK(sets.components() == 8);
    CHECK_FALSE(sets.connected(0, 7));
    for (int width = 1; width < 8; width *= 2)
        for (int i = 0; i < 8; i += 2 * width)
            CHECK(sets.unite(i, i + width));
    const int root = sets.find(0);
    for (int i = 0; i < 8; ++i) CHECK(sets.find(i) == root);
    CHECK(sets.connected(7, 1));
    CHECK_FALSE(sets.unite(7, 0));
    CHECK_FALSE(sets.unite(3, 3));
    CHECK(sets.components() == 1);
}

TEST_CASE("Disjoint set rejects invalid sizes and IDs") {
    CHECK_THROWS_AS(DisjointSet(-1), std::invalid_argument);
    DisjointSet empty(0);
    CHECK(empty.components() == 0);
    CHECK_THROWS_AS(empty.find(0), std::out_of_range);
    DisjointSet sets(2);
    CHECK_THROWS_AS(sets.find(-1), std::out_of_range);
    CHECK_THROWS_AS(sets.unite(0, 2), std::out_of_range);
    CHECK(sets.components() == 2);
}
