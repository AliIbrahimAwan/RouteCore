#include <doctest/doctest.h>
#include "ds/HashTable.h"
#include "model/Types.h"
#include <string>

TEST_CASE("Colliding IPs remain independent after overwrite and erase") {
    HashTable<std::string, NodeRef> index;
    // The final digits differ by eight, so both keys share the initial djb2 bucket.
    index.put("192.168.1.10", {NodeKind::Device, 0});
    index.put("192.168.1.18", {NodeKind::Device, 1});
    index.put("192.168.1.18", {NodeKind::Device, 2});
    CHECK(index.size() == 2);
    CHECK(index.erase("192.168.1.10"));
    CHECK_FALSE(index.erase("192.168.1.10"));
    NodeRef result{};
    REQUIRE(index.get("192.168.1.18", result));
    CHECK(result.id == 2);
    CHECK_FALSE(index.get("missing", result));
    CHECK(result.id == 2);
}

TEST_CASE("Repeated rehash preserves every mapping") {
    HashTable<std::string, int> table;
    for (int i = 0; i < 512; ++i) table.put(std::to_string(i), i);
    CHECK(table.size() == 512);
    for (int i = 0; i < 512; ++i) {
        int value = -1;
        REQUIRE(table.get(std::to_string(i), value));
        CHECK(value == i);
    }
    table.clear();
    CHECK(table.size() == 0);
    CHECK_FALSE(table.contains("42"));
    table.put("42", 7);
    CHECK(table.contains("42"));
}
