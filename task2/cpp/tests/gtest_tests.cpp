#include <gtest/gtest.h>

#include "scenarios.hpp"

TEST(LR3, Array) {
    EXPECT_NO_THROW(lr3::test::arrayScenario());
}
TEST(LR3, SinglyList) {
    EXPECT_NO_THROW(lr3::test::singlyListScenario());
}
TEST(LR3, DoublyList) {
    EXPECT_NO_THROW(lr3::test::doublyListScenario());
}
TEST(LR3, Stack) {
    EXPECT_NO_THROW(lr3::test::stackScenario());
}
TEST(LR3, Queue) {
    EXPECT_NO_THROW(lr3::test::queueScenario());
}
TEST(LR3, ChainedHash) {
    EXPECT_NO_THROW(lr3::test::chainedHashScenario());
}
TEST(LR3, CuckooHash) {
    EXPECT_NO_THROW(lr3::test::cuckooHashScenario());
}
TEST(LR3, CompleteBinaryTree) {
    EXPECT_NO_THROW(lr3::test::treeScenario());
}
TEST(LR3, Serialization) {
    EXPECT_NO_THROW(lr3::test::serializationScenario());
}
TEST(LR3, Database) {
    EXPECT_NO_THROW(lr3::test::databaseScenario());
}
