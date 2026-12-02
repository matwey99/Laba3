#include <catch2/catch_test_macros.hpp>

#include "scenarios.hpp"

TEST_CASE("Array", "[lr3]") {
    CHECK_NOTHROW(lr3::test::arrayScenario());
}
TEST_CASE("Singly linked list", "[lr3]") {
    CHECK_NOTHROW(lr3::test::singlyListScenario());
}
TEST_CASE("Doubly linked list", "[lr3]") {
    CHECK_NOTHROW(lr3::test::doublyListScenario());
}
TEST_CASE("Stack", "[lr3]") {
    CHECK_NOTHROW(lr3::test::stackScenario());
}
TEST_CASE("Queue", "[lr3]") {
    CHECK_NOTHROW(lr3::test::queueScenario());
}
TEST_CASE("Chained hash table", "[lr3]") {
    CHECK_NOTHROW(lr3::test::chainedHashScenario());
}
TEST_CASE("Cuckoo hash table", "[lr3]") {
    CHECK_NOTHROW(lr3::test::cuckooHashScenario());
}
TEST_CASE("Complete binary tree", "[lr3]") {
    CHECK_NOTHROW(lr3::test::treeScenario());
}
TEST_CASE("Serialization", "[lr3]") {
    CHECK_NOTHROW(lr3::test::serializationScenario());
}
TEST_CASE("Database", "[lr3]") {
    CHECK_NOTHROW(lr3::test::databaseScenario());
}
