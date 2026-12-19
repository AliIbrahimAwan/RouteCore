#include <doctest/doctest.h>
#include "algo/Sorting.h"
#include "model/Link.h"
#include <functional>

TEST_CASE("Merge sort preserves the input order of tied edges across halves") {
    std::vector<Link> links{{0, 0, 1, 3}, {1, 0, 2, 1}, {2, 1, 2, 3},
                            {3, 1, 3, 1}, {4, 2, 3, 2}};
    mergeSort(links, [](const Link& a, const Link& b) { return a.cost < b.cost; });
    const std::vector<int> expected{1, 3, 4, 0, 2};
    REQUIRE(links.size() == expected.size());
    for (std::size_t i = 0; i < links.size(); ++i) CHECK(links[i].id == expected[i]);
}

TEST_CASE("Merge sort supports custom order and short ranges") {
    std::vector<int> values;
    mergeSort(values, std::greater<int>{});
    CHECK(values.empty());
    values.push_back(4);
    mergeSort(values, std::greater<int>{});
    CHECK(values.front() == 4);
    values = {-2, 0, 1, 3, 5, 7};
    const std::vector<int> expected{7, 5, 3, 1, 0, -2};
    mergeSort(values, std::greater<int>{});
    CHECK(values == expected);
    mergeSort(values, std::greater<int>{});
    CHECK(values == expected);
}
