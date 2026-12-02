#define BOOST_TEST_MODULE LR3BoostTests
#include <boost/test/unit_test.hpp>

#include "scenarios.hpp"

BOOST_AUTO_TEST_SUITE(lr3_suite)

BOOST_AUTO_TEST_CASE(array_test) {
    BOOST_CHECK_NO_THROW(lr3::test::arrayScenario());
}
BOOST_AUTO_TEST_CASE(singly_list_test) {
    BOOST_CHECK_NO_THROW(lr3::test::singlyListScenario());
}
BOOST_AUTO_TEST_CASE(doubly_list_test) {
    BOOST_CHECK_NO_THROW(lr3::test::doublyListScenario());
}
BOOST_AUTO_TEST_CASE(stack_test) {
    BOOST_CHECK_NO_THROW(lr3::test::stackScenario());
}
BOOST_AUTO_TEST_CASE(queue_test) {
    BOOST_CHECK_NO_THROW(lr3::test::queueScenario());
}
BOOST_AUTO_TEST_CASE(chained_hash_test) {
    BOOST_CHECK_NO_THROW(lr3::test::chainedHashScenario());
}
BOOST_AUTO_TEST_CASE(cuckoo_hash_test) {
    BOOST_CHECK_NO_THROW(lr3::test::cuckooHashScenario());
}
BOOST_AUTO_TEST_CASE(tree_test) {
    BOOST_CHECK_NO_THROW(lr3::test::treeScenario());
}
BOOST_AUTO_TEST_CASE(serialization_test) {
    BOOST_CHECK_NO_THROW(lr3::test::serializationScenario());
}
BOOST_AUTO_TEST_CASE(database_test) {
    BOOST_CHECK_NO_THROW(lr3::test::databaseScenario());
}

BOOST_AUTO_TEST_SUITE_END()
