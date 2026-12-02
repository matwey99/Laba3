#include "scenarios.hpp"

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "array.hpp"
#include "database.hpp"
#include "dlist.hpp"
#include "hashtable.hpp"
#include "queue.hpp"
#include "serialization.hpp"
#include "slist.hpp"
#include "stack.hpp"
#include "tree.hpp"

namespace lr3::test {
namespace {

class Failure : public std::runtime_error {
   public:
    explicit Failure(const std::string& message) : std::runtime_error(message) {}
};

template <typename T>
std::string toText(const T& value);

inline std::string toText(std::nullopt_t) {
    return "nullopt";
}

template <typename T>
std::string toText(const std::optional<T>& value) {
    return value.has_value() ? toText(*value) : "nullopt";
}

template <typename T>
std::string toText(const std::vector<T>& values) {
    std::ostringstream out;
    out << '[';
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (i > 0) {
            out << ", ";
        }
        out << toText(values[i]);
    }
    out << ']';
    return out.str();
}

template <typename T>
std::string toText(const T& value) {
    if constexpr (std::is_same_v<T, std::string>) {
        return value;
    } else if constexpr (std::is_arithmetic_v<T>) {
        return std::to_string(value);
    } else {
        std::ostringstream out;
        out << value;
        return out.str();
    }
}

#define LR3_CHECK(condition)                                                       \
    do {                                                                           \
        if (!(condition)) {                                                        \
            throw Failure(std::string(__FILE__) + ":" + std::to_string(__LINE__) + \
                          ": check failed: " #condition);                          \
        }                                                                          \
    } while (false)

#define LR3_CHECK_EQ(actual, expected)                                             \
    do {                                                                           \
        const auto& actualValue = (actual);                                        \
        const auto& expectedValue = (expected);                                    \
        if (!(actualValue == expectedValue)) {                                     \
            throw Failure(std::string(__FILE__) + ":" + std::to_string(__LINE__) + \
                          ": expected '" + toText(expectedValue) + "', got '" +    \
                          toText(actualValue) + "'");                              \
        }                                                                          \
    } while (false)

#define LR3_CHECK_THROW(expression, exceptionType)                                 \
    do {                                                                           \
        bool caught = false;                                                       \
        try {                                                                      \
            (void)(expression);                                                    \
        } catch (const exceptionType&) {                                           \
            caught = true;                                                         \
        } catch (...) {                                                            \
        }                                                                          \
        if (!caught) {                                                             \
            throw Failure(std::string(__FILE__) + ":" + std::to_string(__LINE__) + \
                          ": expected exception " #exceptionType);                 \
        }                                                                          \
    } while (false)

template <typename ContainerType>
ContainerType roundTrip(const ContainerType& source) {
    std::ostringstream buffer(std::ios::binary);
    BinaryWriter writer(buffer);
    const auto* serializable = dynamic_cast<const Serializable*>(&source);
    LR3_CHECK(serializable != nullptr);
    serializable->serialize(writer);
    LR3_CHECK(writer.bytesWritten() > 0);

    std::istringstream input(buffer.str(), std::ios::binary);
    BinaryReader reader(input);
    ContainerType result;
    auto* target = dynamic_cast<Serializable*>(&result);
    LR3_CHECK(target != nullptr);
    target->deserialize(reader);
    LR3_CHECK(reader.eof());
    return result;
}

template <typename ContainerType>
ContainerType textRoundTrip(const ContainerType& source) {
    std::ostringstream buffer;
    const auto* serializable = dynamic_cast<const TextSerializable*>(&source);
    LR3_CHECK(serializable != nullptr);
    serializable->serializeText(buffer);
    LR3_CHECK(!buffer.str().empty());

    std::istringstream input(buffer.str());
    ContainerType result;
    auto* target = dynamic_cast<TextSerializable*>(&result);
    LR3_CHECK(target != nullptr);
    target->deserializeText(input);
    input >> std::ws;
    LR3_CHECK(input.eof());
    return result;
}

std::string printed(const Container& container) {
    std::ostringstream out;
    container.print(out);
    return out.str();
}

std::filesystem::path temporaryPath(const std::string& name) {
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    return std::filesystem::temp_directory_path() /
           ("lr3_" + name + "_" + std::to_string(stamp) + ".bin");
}

void arrayScenarioImpl() {
    Array<std::string> array(1);
    LR3_CHECK(array.empty());
    LR3_CHECK_EQ(array.size(), 0U);
    LR3_CHECK_EQ(array.capacity(), 1U);
    LR3_CHECK(array.begin() == array.end());

    array.pushBack("a");
    array.pushBack(std::string("b"));
    LR3_CHECK_EQ(array.size(), 2U);
    LR3_CHECK(array.capacity() >= 2U);

    LR3_CHECK(array.insertAt(0, "z"));
    LR3_CHECK(array.insertAt(3, std::string("tail")));
    LR3_CHECK(!array.insertAt(99, "bad"));
    LR3_CHECK_EQ(array.size(), 4U);

    std::string value;
    LR3_CHECK(array.getAt(0, value));
    LR3_CHECK_EQ(value, "z");
    LR3_CHECK(!array.getAt(99, value));
    LR3_CHECK_EQ(array.at(1), "a");
    array.at(1) = "A";
    LR3_CHECK_EQ(array.at(1), "A");
    LR3_CHECK_THROW(array.at(99), std::out_of_range);
    const Array<std::string>& constArray = array;
    LR3_CHECK_EQ(constArray.at(2), "b");
    LR3_CHECK_THROW(constArray.at(99), std::out_of_range);

    LR3_CHECK(array.setAt(2, "B"));
    LR3_CHECK(array.setAt(2, std::string("BB")));
    LR3_CHECK(!array.setAt(99, "bad"));
    LR3_CHECK_EQ(array.toVector(), (std::vector<std::string>{"z", "A", "BB", "tail"}));

    std::size_t visited = 0;
    for (const auto& item : array) {
        (void)item;
        ++visited;
    }
    LR3_CHECK_EQ(visited, 4U);
    visited = 0;
    for (const auto& item : constArray) {
        (void)item;
        ++visited;
    }
    LR3_CHECK_EQ(visited, 4U);

    LR3_CHECK(array.removeAt(1));
    LR3_CHECK(!array.removeAt(99));
    LR3_CHECK_EQ(array.size(), 3U);
    LR3_CHECK_EQ(array.toVector(), (std::vector<std::string>{"z", "BB", "tail"}));

    Array<std::string> copy(array);
    copy.pushBack("copy");
    LR3_CHECK_EQ(array.size(), 3U);
    LR3_CHECK_EQ(copy.size(), 4U);
    Array<std::string> assigned;
    assigned = array;
    LR3_CHECK_EQ(assigned.size(), 3U);
    Array<std::string> moved(std::move(copy));
    LR3_CHECK(copy.empty());
    LR3_CHECK_EQ(moved.size(), 4U);
    copy = std::move(moved);
    LR3_CHECK_EQ(copy.size(), 4U);
    copy = copy;
    LR3_CHECK_EQ(copy.size(), 4U);

    LR3_CHECK_EQ(printed(array), "[z, BB, tail]");
    array.clear();
    LR3_CHECK(array.empty());
    LR3_CHECK_EQ(array.size(), 0U);
    LR3_CHECK(array.capacity() >= 3U);

    Array<std::string> restored = roundTrip(copy);
    LR3_CHECK_EQ(restored.toVector(), copy.toVector());
    Array<std::string> textRestored = textRoundTrip(copy);
    LR3_CHECK_EQ(textRestored.toVector(), copy.toVector());

    Array<std::string> spaced;
    spaced.pushBack("hello world");
    spaced.pushBack("quote \"inside\"");
    Array<std::string> spacedRestored = textRoundTrip(spaced);
    LR3_CHECK_EQ(spacedRestored.toVector(), spaced.toVector());

    Array<int> numbers;
    numbers.pushBack(10);
    numbers.pushBack(-20);
    numbers.insertAt(1, 15);
    Array<int> numbersRestored = roundTrip(numbers);
    LR3_CHECK_EQ(numbersRestored.toVector(), (std::vector<int>{10, 15, -20}));
    Array<int> numbersTextRestored = textRoundTrip(numbers);
    LR3_CHECK_EQ(numbersTextRestored.toVector(), (std::vector<int>{10, 15, -20}));

    LR3_CHECK_EQ(numbers.size(), 3U);
    LR3_CHECK(!numbers.empty());
    LR3_CHECK_EQ(numbers.typeName(), "Array");
    Array<int> growingNumbers(1);
    growingNumbers.pushBack(1);
    growingNumbers.pushBack(2);
    std::ostringstream growingNumbersPrint;
    growingNumbers.print(growingNumbersPrint);
    LR3_CHECK_EQ(growingNumbersPrint.str(), "[1, 2]");
    growingNumbers.clear();
    LR3_CHECK(growingNumbers.empty());

    Array<double> doubles;
    doubles.pushBack(1.5);
    doubles.pushBack(-2.25);
    LR3_CHECK_EQ(roundTrip(doubles).toVector(), (std::vector<double>{1.5, -2.25}));
    LR3_CHECK_EQ(textRoundTrip(doubles).toVector(), doubles.toVector());
    LR3_CHECK_EQ(doubles.size(), 2U);
    LR3_CHECK(!doubles.empty());
    LR3_CHECK_EQ(doubles.typeName(), "Array");
    Array<double> growingDoubles(1);
    growingDoubles.pushBack(0.5);
    growingDoubles.pushBack(1.5);
    std::ostringstream growingDoublesPrint;
    growingDoubles.print(growingDoublesPrint);
    LR3_CHECK_EQ(growingDoublesPrint.str(), "[0.5, 1.5]");
    growingDoubles.clear();
    LR3_CHECK(growingDoubles.empty());

    Array<bool> flags;
    flags.pushBack(true);
    flags.pushBack(false);
    const Array<bool> flagsRestored = roundTrip(flags);
    LR3_CHECK(flagsRestored.at(0));
    LR3_CHECK(!flagsRestored.at(1));
    const Array<bool> flagsTextRestored = textRoundTrip(flags);
    LR3_CHECK(flagsTextRestored.at(0));
    LR3_CHECK(!flagsTextRestored.at(1));
    LR3_CHECK_EQ(flags.size(), 2U);
    LR3_CHECK(!flags.empty());
    LR3_CHECK_EQ(flags.typeName(), "Array");
    Array<bool> growingFlags(1);
    growingFlags.pushBack(true);
    growingFlags.pushBack(false);
    std::ostringstream growingFlagsPrint;
    growingFlags.print(growingFlagsPrint);
    LR3_CHECK_EQ(growingFlagsPrint.str(), "[1, 0]");
    growingFlags.clear();
    LR3_CHECK(growingFlags.empty());
}

void singlyListScenarioImpl() {
    SinglyLinkedList<std::string> list;
    LR3_CHECK(list.empty());
    LR3_CHECK_EQ(list.size(), 0U);
    LR3_CHECK_EQ(printed(list), "[]");
    LR3_CHECK_EQ(list.popFront(), std::nullopt);
    LR3_CHECK_EQ(list.popBack(), std::nullopt);
    LR3_CHECK_EQ(list.removeBefore("x"), std::nullopt);
    LR3_CHECK_EQ(list.removeAfter("x"), std::nullopt);

    list.pushBack("b");
    list.pushFront("a");
    list.pushBack(std::string("c"));
    list.pushFront(std::string("z"));
    LR3_CHECK_EQ(list.toVector(), (std::vector<std::string>{"z", "a", "b", "c"}));
    LR3_CHECK_EQ(list.front(), "z");
    LR3_CHECK_EQ(list.back(), "c");
    const auto& constList = list;
    LR3_CHECK_EQ(constList.front(), "z");
    LR3_CHECK_EQ(constList.back(), "c");

    LR3_CHECK(list.insertBefore("a", "before-a"));
    LR3_CHECK(list.insertBefore("z", "new-head"));
    LR3_CHECK(list.insertAfter("c", "after-c"));
    LR3_CHECK(list.insertAfter("a", "after-a"));
    LR3_CHECK(!list.insertBefore("missing", "x"));
    LR3_CHECK(!list.insertAfter("missing", "x"));
    LR3_CHECK_EQ(list.toVector(), (std::vector<std::string>{"new-head", "z", "before-a", "a",
                                                            "after-a", "b", "c", "after-c"}));

    LR3_CHECK(list.find("a") != nullptr);
    LR3_CHECK(constList.find("a") != nullptr);
    LR3_CHECK(list.find("missing") == nullptr);
    LR3_CHECK(constList.find("missing") == nullptr);
    LR3_CHECK_EQ(*list.findIf([](const std::string& item) { return item == "b"; }), "b");
    LR3_CHECK(list.findIf([](const std::string& item) { return item == "no"; }) == nullptr);
    LR3_CHECK_EQ(*constList.findIf([](const std::string& item) { return item == "c"; }), "c");
    LR3_CHECK(constList.findIf([](const std::string& item) { return item == "no"; }) == nullptr);

    std::string value;
    LR3_CHECK(list.get(3, value));
    LR3_CHECK_EQ(value, "a");
    LR3_CHECK(!list.get(99, value));
    LR3_CHECK_EQ(list.removeBefore("a"), std::optional<std::string>("before-a"));
    LR3_CHECK_EQ(list.removeBefore("new-head"), std::nullopt);
    LR3_CHECK_EQ(list.removeAfter("c"), std::optional<std::string>("after-c"));
    LR3_CHECK_EQ(list.removeAfter("after-c"), std::nullopt);
    LR3_CHECK_EQ(list.removeAfter("missing"), std::nullopt);
    LR3_CHECK_EQ(list.removeValue("b"), std::optional<std::string>("b"));
    LR3_CHECK_EQ(list.removeValue("b"), std::nullopt);
    LR3_CHECK_EQ(list.removeIf([](const std::string& item) { return item == "after-a"; }),
                 std::optional<std::string>("after-a"));
    LR3_CHECK_EQ(list.removeIf([](const std::string& item) { return item == "no"; }), std::nullopt);
    LR3_CHECK_EQ(list.toVector(), (std::vector<std::string>{"new-head", "z", "a", "c"}));

    list.reverse();
    LR3_CHECK_EQ(list.toVector(), (std::vector<std::string>{"c", "a", "z", "new-head"}));
    LR3_CHECK_EQ(printed(list), "[c -> a -> z -> new-head]");
    std::ostringstream reversePrint;
    list.printReverse(reversePrint);
    LR3_CHECK_EQ(reversePrint.str(), "[new-head -> z -> a -> c]");

    const auto removedFront = list.popFront();
    LR3_CHECK_EQ(removedFront, std::optional<std::string>("c"));
    const auto removedBack = list.popBack();
    LR3_CHECK_EQ(removedBack, std::optional<std::string>("new-head"));
    LR3_CHECK_EQ(list.toVector(), (std::vector<std::string>{"a", "z"}));

    SinglyLinkedList<std::string> single;
    single.pushBack("only");
    LR3_CHECK_EQ(single.popBack(), std::optional<std::string>("only"));
    LR3_CHECK(single.empty());
    LR3_CHECK_THROW(single.front(), std::out_of_range);

    SinglyLinkedList<std::string> ends;
    ends.pushBack("first");
    ends.pushBack("middle");
    ends.pushBack("last");
    LR3_CHECK_EQ(ends.removeIf([](const std::string& item) { return item == "first"; }),
                 std::optional<std::string>("first"));
    LR3_CHECK_EQ(ends.removeIf([](const std::string& item) { return item == "last"; }),
                 std::optional<std::string>("last"));
    LR3_CHECK_EQ(ends.toVector(), (std::vector<std::string>{"middle"}));

    SinglyLinkedList<std::string> beforeSecond;
    beforeSecond.pushBack("first");
    beforeSecond.pushBack("second");
    LR3_CHECK_EQ(beforeSecond.removeBefore("second"), std::optional<std::string>("first"));
    LR3_CHECK_EQ(beforeSecond.toVector(), (std::vector<std::string>{"second"}));
    LR3_CHECK_EQ(beforeSecond.removeBefore("second"), std::nullopt);

    SinglyLinkedList<std::string> copy(list);
    copy.pushBack("copy");
    LR3_CHECK_EQ(list.size(), 2U);
    SinglyLinkedList<std::string> assigned;
    assigned = list;
    LR3_CHECK_EQ(assigned.toVector(), list.toVector());
    SinglyLinkedList<std::string> moved(std::move(copy));
    LR3_CHECK(copy.empty());
    LR3_CHECK_EQ(moved.size(), 3U);
    copy = std::move(moved);
    LR3_CHECK_EQ(copy.size(), 3U);
    copy.pushBack("self");
    assigned = copy;
    LR3_CHECK_EQ(assigned.toVector(), copy.toVector());

    SinglyLinkedList<std::string> restored = roundTrip(copy);
    LR3_CHECK_EQ(restored.toVector(), copy.toVector());
    SinglyLinkedList<std::string> textRestored = textRoundTrip(copy);
    LR3_CHECK_EQ(textRestored.toVector(), copy.toVector());

    copy.clear();
    LR3_CHECK(copy.empty());
    LR3_CHECK_EQ(copy.toVector(), std::vector<std::string>{});
    LR3_CHECK_EQ(roundTrip(copy).size(), 0U);
    LR3_CHECK_EQ(copy.typeName(), "SinglyLinkedList");
}

void doublyListScenarioImpl() {
    DoublyLinkedList<std::string> list;
    LR3_CHECK(list.empty());
    LR3_CHECK_EQ(list.size(), 0U);
    LR3_CHECK_EQ(printed(list), "[]");
    LR3_CHECK_EQ(list.popFront(), std::nullopt);
    LR3_CHECK_EQ(list.popBack(), std::nullopt);
    LR3_CHECK_EQ(list.removeBefore("x"), std::nullopt);
    LR3_CHECK_EQ(list.removeAfter("x"), std::nullopt);

    list.pushBack("b");
    list.pushFront("a");
    list.pushBack("c");
    LR3_CHECK_EQ(list.toVector(), (std::vector<std::string>{"a", "b", "c"}));
    LR3_CHECK_EQ(list.toVectorReverse(), (std::vector<std::string>{"c", "b", "a"}));
    LR3_CHECK_EQ(list.front(), "a");
    LR3_CHECK_EQ(list.back(), "c");
    const auto& constList = list;
    LR3_CHECK_EQ(constList.front(), "a");
    LR3_CHECK_EQ(constList.back(), "c");

    LR3_CHECK(list.insertBefore("b", "before-b"));
    LR3_CHECK(list.insertBefore("a", "new-head"));
    LR3_CHECK(list.insertAfter("c", "after-c"));
    LR3_CHECK(list.insertAfter("b", "after-b"));
    LR3_CHECK(!list.insertBefore("missing", "x"));
    LR3_CHECK(!list.insertAfter("missing", "x"));
    LR3_CHECK_EQ(list.toVector(), (std::vector<std::string>{"new-head", "a", "before-b", "b",
                                                            "after-b", "c", "after-c"}));

    LR3_CHECK(list.find("b") != nullptr);
    LR3_CHECK(constList.find("b") != nullptr);
    LR3_CHECK(list.find("missing") == nullptr);
    LR3_CHECK(constList.find("missing") == nullptr);
    LR3_CHECK_EQ(*list.findIf([](const std::string& item) { return item == "c"; }), "c");
    LR3_CHECK(list.findIf([](const std::string& item) { return item == "no"; }) == nullptr);
    LR3_CHECK_EQ(*constList.findIf([](const std::string& item) { return item == "a"; }), "a");
    LR3_CHECK(constList.findIf([](const std::string& item) { return item == "no"; }) == nullptr);

    std::string value;
    LR3_CHECK(list.get(1, value));
    LR3_CHECK_EQ(value, "a");
    LR3_CHECK(!list.get(99, value));

    LR3_CHECK_EQ(list.removeBefore("b"), std::optional<std::string>("before-b"));
    LR3_CHECK_EQ(list.removeBefore("new-head"), std::nullopt);
    LR3_CHECK_EQ(list.removeAfter("b"), std::optional<std::string>("after-b"));
    LR3_CHECK_EQ(list.removeAfter("after-c"), std::nullopt);
    LR3_CHECK_EQ(list.removeAfter("missing"), std::nullopt);
    LR3_CHECK_EQ(list.removeValue("a"), std::optional<std::string>("a"));
    LR3_CHECK_EQ(list.removeValue("a"), std::nullopt);
    LR3_CHECK_EQ(list.removeValue("b"), std::optional<std::string>("b"));
    LR3_CHECK_EQ(list.removeIf([](const std::string& item) { return item == "c"; }),
                 std::optional<std::string>("c"));
    LR3_CHECK_EQ(list.removeIf([](const std::string& item) { return item == "no"; }), std::nullopt);
    LR3_CHECK_EQ(list.toVector(), (std::vector<std::string>{"new-head", "after-c"}));

    list.reverse();
    LR3_CHECK_EQ(list.toVector(), (std::vector<std::string>{"after-c", "new-head"}));
    LR3_CHECK_EQ(list.toVectorReverse(), (std::vector<std::string>{"new-head", "after-c"}));
    LR3_CHECK_EQ(printed(list), "[after-c <-> new-head]");
    std::ostringstream reversePrint;
    list.printReverse(reversePrint);
    LR3_CHECK_EQ(reversePrint.str(), "[new-head <-> after-c]");

    LR3_CHECK_EQ(list.popFront(), std::optional<std::string>("after-c"));
    LR3_CHECK_EQ(list.popBack(), std::optional<std::string>("new-head"));
    LR3_CHECK(list.empty());

    DoublyLinkedList<std::string> single;
    single.pushBack("only");
    LR3_CHECK_EQ(single.popBack(), std::optional<std::string>("only"));
    LR3_CHECK(single.empty());
    LR3_CHECK_THROW(single.back(), std::out_of_range);

    DoublyLinkedList<std::string> copy(single);
    copy.pushBack("x");
    LR3_CHECK_EQ(single.size(), 0U);
    DoublyLinkedList<std::string> assigned;
    assigned = copy;
    LR3_CHECK_EQ(assigned.toVector(), copy.toVector());
    DoublyLinkedList<std::string> moved(std::move(copy));
    LR3_CHECK(copy.empty());
    LR3_CHECK_EQ(moved.size(), 1U);
    copy = std::move(moved);
    LR3_CHECK_EQ(copy.size(), 1U);
    copy = copy;
    LR3_CHECK_EQ(copy.size(), 1U);

    DoublyLinkedList<std::string> restored = roundTrip(copy);
    LR3_CHECK_EQ(restored.toVector(), copy.toVector());
    LR3_CHECK_EQ(restored.toVectorReverse(), copy.toVectorReverse());
    DoublyLinkedList<std::string> textRestored = textRoundTrip(copy);
    LR3_CHECK_EQ(textRestored.toVector(), copy.toVector());
    copy.clear();
    LR3_CHECK(copy.empty());
    LR3_CHECK_EQ(copy.typeName(), "DoublyLinkedList");
}

void stackScenarioImpl() {
    Stack<std::string> stack;
    LR3_CHECK(stack.empty());
    LR3_CHECK_EQ(stack.size(), 0U);
    LR3_CHECK_THROW(stack.pop(), std::underflow_error);
    LR3_CHECK_THROW(stack.top(), std::out_of_range);
    std::string value;
    LR3_CHECK(!stack.tryPop(value));

    stack.push("one");
    stack.push(std::string("two"));
    LR3_CHECK_EQ(stack.size(), 2U);
    LR3_CHECK_EQ(stack.top(), "two");
    LR3_CHECK_EQ(stack.peek(), "two");
    const auto& constStack = stack;
    LR3_CHECK_EQ(constStack.top(), "two");
    LR3_CHECK_EQ(printed(stack), "top -> [two -> one]");

    LR3_CHECK(stack.tryPop(value));
    LR3_CHECK_EQ(value, "two");
    LR3_CHECK_EQ(stack.pop(), "one");
    LR3_CHECK(stack.empty());

    Stack<std::string> copy;
    copy.push("x");
    copy.push("y");
    Stack<std::string> copied(copy);
    copied.push("z");
    LR3_CHECK_EQ(copy.size(), 2U);
    LR3_CHECK_EQ(copied.size(), 3U);
    Stack<std::string> restored = roundTrip(copied);
    LR3_CHECK_EQ(restored.size(), 3U);
    LR3_CHECK_EQ(restored.pop(), "z");
    Stack<std::string> textRestored = textRoundTrip(copied);
    LR3_CHECK_EQ(textRestored.size(), 3U);
    LR3_CHECK_EQ(textRestored.pop(), "z");
    LR3_CHECK_EQ(restored.pop(), "y");
    LR3_CHECK_EQ(restored.pop(), "x");
    copied.clear();
    LR3_CHECK(copied.empty());
    LR3_CHECK_EQ(roundTrip(copied).size(), 0U);
}

void queueScenarioImpl() {
    Queue<std::string> queue;
    LR3_CHECK(queue.empty());
    LR3_CHECK_EQ(queue.size(), 0U);
    LR3_CHECK_THROW(queue.pop(), std::underflow_error);
    LR3_CHECK_THROW(queue.front(), std::out_of_range);
    std::string value;
    LR3_CHECK(!queue.tryPop(value));

    queue.push("one");
    queue.push(std::string("two"));
    LR3_CHECK_EQ(queue.size(), 2U);
    LR3_CHECK_EQ(queue.front(), "one");
    LR3_CHECK_EQ(queue.back(), "two");
    LR3_CHECK_EQ(queue.peek(), "one");
    const auto& constQueue = queue;
    LR3_CHECK_EQ(constQueue.front(), "one");
    LR3_CHECK_EQ(constQueue.back(), "two");
    LR3_CHECK_EQ(printed(queue), "front -> [one -> two] -> back");

    LR3_CHECK(queue.tryPop(value));
    LR3_CHECK_EQ(value, "one");
    LR3_CHECK_EQ(queue.pop(), "two");
    LR3_CHECK(queue.empty());

    Queue<std::string> copy;
    copy.push("x");
    copy.push("y");
    Queue<std::string> copied(copy);
    copied.push("z");
    LR3_CHECK_EQ(copy.size(), 2U);
    LR3_CHECK_EQ(copied.size(), 3U);
    Queue<std::string> restored = roundTrip(copied);
    LR3_CHECK_EQ(restored.size(), 3U);
    LR3_CHECK_EQ(restored.pop(), "x");
    Queue<std::string> textRestored = textRoundTrip(copied);
    LR3_CHECK_EQ(textRestored.size(), 3U);
    LR3_CHECK_EQ(textRestored.pop(), "x");
    LR3_CHECK_EQ(restored.pop(), "y");
    LR3_CHECK_EQ(restored.pop(), "z");
    copied.clear();
    LR3_CHECK(copied.empty());
    LR3_CHECK_EQ(roundTrip(copied).size(), 0U);
}

void chainedHashScenarioImpl() {
    LR3_CHECK(keyToInt("abc") == keyToInt("abc"));
    LR3_CHECK(hashDivision("abc", 7) < 7U);
    LR3_CHECK(hashMultiplication("abc", 7) < 7U);
    LR3_CHECK_THROW(hashDivision("abc", 0), std::invalid_argument);
    LR3_CHECK_THROW(hashMultiplication("abc", 0), std::invalid_argument);
    LR3_CHECK_THROW(ChainedHashTable<std::string>(4, 0.0), std::invalid_argument);
    LR3_CHECK_THROW(ChainedHashTable<std::string>(4, 1.5), std::invalid_argument);

    ChainedHashTable<std::string> table(2);
    LR3_CHECK(table.empty());
    LR3_CHECK_EQ(table.size(), 0U);
    LR3_CHECK_EQ(table.bucketCount(), 2U);
    LR3_CHECK(table.insert("one", "1"));
    LR3_CHECK(table.insert("two", "2"));
    LR3_CHECK(!table.insert("one", "duplicate"));
    LR3_CHECK(table.contains("one"));
    LR3_CHECK(!table.contains("three"));

    std::string value;
    LR3_CHECK(table.get("one", value));
    LR3_CHECK_EQ(value, "1");
    LR3_CHECK(!table.get("three", value));
    LR3_CHECK(table.getPtr("one") != nullptr);
    const auto& constTable = table;
    LR3_CHECK(constTable.getPtr("two") != nullptr);
    LR3_CHECK(constTable.getPtr("three") == nullptr);
    table.getPtr("one")->append("!");
    LR3_CHECK(table.get("one", value));
    LR3_CHECK_EQ(value, "1!");

    table.set("one", "11");
    table.set("three", "3");
    LR3_CHECK_EQ(table.size(), 3U);
    LR3_CHECK(table.loadFactor() > 0.0);
    LR3_CHECK_EQ(table.bucketCount(), 4U);
    LR3_CHECK(table.remove("two"));
    LR3_CHECK(!table.remove("two"));
    LR3_CHECK_EQ(table.size(), 2U);
    LR3_CHECK_EQ(printed(table).substr(0, 1), "{");
    LR3_CHECK(printed(table).find("one: 11") != std::string::npos);

    for (int i = 0; i < 30; ++i) {
        table.set("key" + std::to_string(i), "value" + std::to_string(i));
    }
    LR3_CHECK_EQ(table.size(), 32U);
    LR3_CHECK(table.bucketCount() >= 16U);
    for (int i = 0; i < 30; ++i) {
        LR3_CHECK(table.get("key" + std::to_string(i), value));
        LR3_CHECK_EQ(value, "value" + std::to_string(i));
    }

    ChainedHashTable<std::string> restored = roundTrip(table);
    LR3_CHECK_EQ(restored.size(), table.size());
    LR3_CHECK_EQ(restored.bucketCount(), table.bucketCount());
    LR3_CHECK(restored.get("key7", value));
    LR3_CHECK_EQ(value, "value7");
    ChainedHashTable<std::string> textRestored = textRoundTrip(table);
    LR3_CHECK_EQ(textRestored.size(), table.size());
    LR3_CHECK(textRestored.get("key7", value));
    LR3_CHECK_EQ(value, "value7");
    ChainedHashTable<std::string> copied(table);
    LR3_CHECK_EQ(copied.size(), table.size());
    table.clear();
    LR3_CHECK(table.empty());
    LR3_CHECK_EQ(table.size(), 0U);
    LR3_CHECK_EQ(roundTrip(table).size(), 0U);
}

void cuckooHashScenarioImpl() {
    LR3_CHECK_THROW(CuckooHashTable<std::string>(4, 0.0), std::invalid_argument);
    LR3_CHECK_THROW(CuckooHashTable<std::string>(4, 1.0), std::invalid_argument);

    CuckooHashTable<std::string> table(4);
    LR3_CHECK(table.empty());
    LR3_CHECK_EQ(table.size(), 0U);
    LR3_CHECK(table.insert("a", "1"));
    LR3_CHECK(table.insert("b", "2"));
    LR3_CHECK(!table.insert("a", "duplicate"));
    LR3_CHECK(table.contains("a"));
    LR3_CHECK(!table.contains("missing"));

    std::string value;
    LR3_CHECK(table.get("a", value));
    LR3_CHECK_EQ(value, "1");
    LR3_CHECK(!table.get("missing", value));
    LR3_CHECK(table.getPtr("b") != nullptr);
    const auto& constTable = table;
    LR3_CHECK(constTable.getPtr("a") != nullptr);
    LR3_CHECK(constTable.getPtr("missing") == nullptr);
    table.set("a", "11");
    LR3_CHECK(table.get("a", value));
    LR3_CHECK_EQ(value, "11");

    for (int i = 0; i < 60; ++i) {
        table.set("k" + std::to_string(i), "v" + std::to_string(i));
    }
    LR3_CHECK_EQ(table.size(), 62U);
    LR3_CHECK(table.bucketCount() >= 4U);
    LR3_CHECK(table.loadFactor() <= 1.0);
    for (int i = 0; i < 60; ++i) {
        LR3_CHECK(table.get("k" + std::to_string(i), value));
        LR3_CHECK_EQ(value, "v" + std::to_string(i));
    }
    LR3_CHECK(table.remove("k0"));
    LR3_CHECK(!table.remove("k0"));
    LR3_CHECK_EQ(table.size(), 61U);
    LR3_CHECK(!table.contains("k0"));
    LR3_CHECK_EQ(printed(table).substr(0, 1), "{");

    CuckooHashTable<std::string> restored = roundTrip(table);
    LR3_CHECK_EQ(restored.size(), table.size());
    LR3_CHECK(restored.get("k1", value));
    LR3_CHECK_EQ(value, "v1");
    CuckooHashTable<std::string> textRestored = textRoundTrip(table);
    LR3_CHECK_EQ(textRestored.size(), table.size());
    LR3_CHECK(textRestored.get("k1", value));
    LR3_CHECK_EQ(value, "v1");
    CuckooHashTable<std::string> copied(table);
    LR3_CHECK_EQ(copied.size(), table.size());
    table.clear();
    LR3_CHECK(table.empty());
    LR3_CHECK_EQ(table.size(), 0U);
    LR3_CHECK_EQ(roundTrip(table).size(), 0U);
}

void treeScenarioImpl() {
    CompleteBinaryTree<std::string> tree;
    LR3_CHECK(tree.empty());
    LR3_CHECK_EQ(tree.size(), 0U);
    LR3_CHECK(tree.isComplete());
    LR3_CHECK(tree.isFull());
    LR3_CHECK_EQ(tree.height(), 0U);
    LR3_CHECK_EQ(tree.lastIndex(), 0U);
    LR3_CHECK_EQ(tree.inorder(), std::vector<std::string>{});
    LR3_CHECK(!tree.search("x"));
    LR3_CHECK_EQ(tree.at(0), std::nullopt);

    tree.insert("a");
    tree.insert("b");
    tree.insert(std::string("c"));
    LR3_CHECK_EQ(tree.size(), 3U);
    LR3_CHECK(tree.isComplete());
    LR3_CHECK(tree.isFull());
    LR3_CHECK_EQ(tree.height(), 2U);
    LR3_CHECK_EQ(tree.lastIndex(), 2U);
    LR3_CHECK(tree.search("b"));
    LR3_CHECK(!tree.search("z"));
    std::string value;
    LR3_CHECK(tree.get(1, value));
    LR3_CHECK_EQ(value, "b");
    LR3_CHECK(!tree.get(9, value));
    LR3_CHECK_EQ(tree.at(2), std::optional<std::string>("c"));
    LR3_CHECK_EQ(tree.at(9), std::nullopt);
    LR3_CHECK_EQ(tree.levelOrder().size(), 3U);
    LR3_CHECK_EQ(tree.inorder(), (std::vector<std::string>{"b", "a", "c"}));
    LR3_CHECK_EQ(tree.preorder(), (std::vector<std::string>{"a", "b", "c"}));
    LR3_CHECK_EQ(tree.postorder(), (std::vector<std::string>{"b", "c", "a"}));
    LR3_CHECK_EQ(tree.bfs(), (std::vector<std::string>{"a", "b", "c"}));
    LR3_CHECK_EQ(printed(tree), "[a, b, c]");

    tree.insert("d");
    LR3_CHECK(tree.isComplete());
    LR3_CHECK(!tree.isFull());
    LR3_CHECK_EQ(tree.height(), 3U);

    CompleteBinaryTree<std::string> incomplete;
    incomplete.buildFromLevelOrder(
        {std::optional<std::string>("a"), std::optional<std::string>("b"),
         std::optional<std::string>("c"), std::nullopt, std::optional<std::string>("e")});
    LR3_CHECK(!incomplete.isComplete());
    LR3_CHECK(!incomplete.isFull());
    LR3_CHECK_EQ(incomplete.size(), 4U);
    LR3_CHECK_EQ(incomplete.height(), 3U);
    LR3_CHECK_EQ(incomplete.lastIndex(), 4U);
    LR3_CHECK_EQ(incomplete.bfs(), (std::vector<std::string>{"a", "b", "c", "e"}));
    LR3_CHECK_EQ(incomplete.inorder(), (std::vector<std::string>{"b", "e", "a", "c"}));
    LR3_CHECK_EQ(incomplete.preorder(), (std::vector<std::string>{"a", "b", "e", "c"}));
    LR3_CHECK_EQ(incomplete.postorder(), (std::vector<std::string>{"e", "b", "c", "a"}));
    LR3_CHECK_EQ(printed(incomplete), "[a, b, c, #, e]");

    CompleteBinaryTree<std::string> brokenParent;
    brokenParent.buildFromLevelOrder(
        {std::optional<std::string>("a"), std::nullopt, std::optional<std::string>("c")});
    LR3_CHECK(!brokenParent.isComplete());
    LR3_CHECK(!brokenParent.isFull());
    LR3_CHECK_EQ(brokenParent.size(), 2U);

    CompleteBinaryTree<std::string> trailing;
    trailing.buildFromLevelOrder({std::optional<std::string>("a"), std::nullopt, std::nullopt});
    LR3_CHECK(trailing.isComplete());
    LR3_CHECK(trailing.isFull());
    LR3_CHECK_EQ(trailing.size(), 1U);
    LR3_CHECK_EQ(trailing.levelOrder().size(), 1U);

    CompleteBinaryTree<std::string> restored = roundTrip(incomplete);
    LR3_CHECK_EQ(restored.size(), incomplete.size());
    LR3_CHECK_EQ(restored.levelOrder(), incomplete.levelOrder());
    LR3_CHECK_EQ(restored.inorder(), incomplete.inorder());
    CompleteBinaryTree<std::string> textRestored = textRoundTrip(incomplete);
    LR3_CHECK_EQ(textRestored.size(), incomplete.size());
    LR3_CHECK_EQ(textRestored.levelOrder(), incomplete.levelOrder());
    LR3_CHECK_EQ(textRestored.inorder(), incomplete.inorder());
    CompleteBinaryTree<std::string> copied(tree);
    LR3_CHECK_EQ(copied.size(), tree.size());
    copied.insert("e");
    LR3_CHECK_EQ(tree.size(), 4U);
    tree.clear();
    LR3_CHECK(tree.empty());
    LR3_CHECK_EQ(roundTrip(tree).size(), 0U);
    LR3_CHECK_EQ(tree.typeName(), "CompleteBinaryTree");
}

void serializationScenarioImpl() {
    {
        std::ostringstream buffer(std::ios::binary);
        BinaryWriter writer(buffer);
        writeMagic(writer, "MAGIC");
        writer.writeU8(7);
        writer.writeU32(42);
        writer.writeU64(1234567890123ULL);
        writer.writeI64(-55);
        writer.writeDouble(3.25);
        writer.writeBool(true);
        writer.writeString("hello");
        LR3_CHECK(writer.bytesWritten() > 25U);

        std::istringstream input(buffer.str(), std::ios::binary);
        BinaryReader reader(input);
        readMagic(reader, "MAGIC");
        LR3_CHECK_EQ(reader.readU8(), 7U);
        LR3_CHECK_EQ(reader.readU32(), 42U);
        LR3_CHECK_EQ(reader.readU64(), 1234567890123ULL);
        LR3_CHECK_EQ(reader.readI64(), -55);
        LR3_CHECK_EQ(reader.readDouble(), 3.25);
        LR3_CHECK(reader.readBool());
        LR3_CHECK_EQ(reader.readString(), "hello");
        LR3_CHECK(reader.eof());
        LR3_CHECK_EQ(reader.bytesRead(), writer.bytesWritten());
    }

    {
        std::istringstream input(std::string("\x02", 1), std::ios::binary);
        BinaryReader reader(input);
        LR3_CHECK_THROW(reader.readBool(), SerializationError);
    }
    {
        std::istringstream input{std::string()};
        BinaryReader reader(input);
        LR3_CHECK_THROW(reader.readU8(), SerializationError);
        LR3_CHECK_THROW(reader.readString(), SerializationError);
        LR3_CHECK_THROW(reader.skip(5), SerializationError);
    }
    {
        std::ostringstream buffer(std::ios::binary);
        BinaryWriter writer(buffer);
        writer.writeU32(1000);
        std::istringstream input(buffer.str(), std::ios::binary);
        BinaryReader reader(input);
        LR3_CHECK_THROW(reader.readString(10), SerializationError);
    }
    {
        std::ostringstream buffer(std::ios::binary);
        BinaryWriter writer(buffer);
        writer.writeU32(5);
        writer.writeRaw("abc", 3);
        std::istringstream input(buffer.str(), std::ios::binary);
        BinaryReader reader(input);
        LR3_CHECK_THROW(reader.readString(), SerializationError);
    }
    {
        std::ostringstream buffer(std::ios::binary);
        BinaryWriter writer(buffer);
        writeMagic(writer, "RIGHT");
        std::istringstream input(buffer.str(), std::ios::binary);
        BinaryReader reader(input);
        LR3_CHECK_THROW(readMagic(reader, "WRONG"), SerializationError);
    }

    Array<std::string> array;
    array.pushBack("x");
    const auto* container = dynamic_cast<const Container*>(&array);
    LR3_CHECK(container != nullptr);
    LR3_CHECK_EQ(container->typeName(), "Array");
    LR3_CHECK_EQ(container->size(), 1U);
    LR3_CHECK(!container->empty());
    std::ostringstream out;
    out << *container;
    LR3_CHECK_EQ(out.str(), "[x]");
}

void databaseScenarioImpl() {
    const auto path = temporaryPath("database");
    const auto path2 = temporaryPath("database_copy");
    const auto textPath = temporaryPath("database_text");
    const auto autoTextPath = temporaryPath("database_auto").replace_extension(".txt");
    const auto emptyPath = temporaryPath("empty");
    const auto brokenPath = temporaryPath("broken");
    std::filesystem::remove(path);
    std::filesystem::remove(path2);
    std::filesystem::remove(textPath);
    std::filesystem::remove(autoTextPath);
    std::filesystem::remove(emptyPath);
    std::filesystem::remove(brokenPath);

    Database database;
    auto exec = [&database](const std::string& query, const std::string& expected) {
        const std::string actual = database.execute(query);
        if (actual != expected) {
            throw Failure("query '" + query + "': expected '" + expected + "', got '" + actual +
                          "'");
        }
    };

    exec("HELP", database.execute("HELP"));
    LR3_CHECK(database.execute("HELP").find("commands:") != std::string::npos);
    LR3_CHECK_THROW(database.execute(""), CommandError);
    LR3_CHECK_THROW(database.execute("UNKNOWN"), CommandError);
    LR3_CHECK_THROW(database.execute("MGET absent 0"), CommandError);

    exec("MCREATE arr 2", "OK");
    exec("MPUSH arr a", "a");
    exec("MPUSH arr b", "b");
    exec("MINSERT arr 1 x", "x");
    exec("MGET arr 1", "x");
    exec("MSET arr 1 y", "y");
    exec("MLEN arr", "3");
    exec("MPRINT arr", "[a, y, b]");
    exec("PRINT arr", "[a, y, b]");
    exec("MDEL arr 1", "y");
    exec("MPRINT arr", "[a, b]");
    LR3_CHECK_THROW(database.execute("MDEL arr 9"), CommandError);
    LR3_CHECK_THROW(database.execute("MPUSH arr"), CommandError);
    LR3_CHECK_THROW(database.execute("FPUSHHEAD arr x"), CommandError);
    LR3_CHECK_EQ(database.changed(), true);
    LR3_CHECK_EQ(database.recordCount(), 1U);
    LR3_CHECK_EQ(database.names().size(), 1U);

    exec("FCREATE fl", "OK");
    exec("FPUSHHEAD fl b", "b");
    exec("FPUSHHEAD fl a", "a");
    exec("FPUSHTAIL fl c", "c");
    exec("FPUSHBEFORE fl b x", "x");
    exec("FPUSHAFTER fl b y", "y");
    exec("FGET fl 2", "b");
    exec("FFIND fl y", "TRUE");
    exec("FFIND fl z", "FALSE");
    exec("FDELBEFORE fl b", "x");
    exec("FDELAFTER fl b", "y");
    exec("FDELVAL fl b", "b");
    exec("FREVERSE fl", "OK");
    exec("FPRINT fl", "[c -> a]");
    exec("FDELHEAD fl", "c");
    exec("FDELTAIL fl", "a");
    exec("FPRINT fl", "[]");
    LR3_CHECK_THROW(database.execute("FDELHEAD fl"), CommandError);
    LR3_CHECK_THROW(database.execute("FGET fl 0"), CommandError);
    LR3_CHECK_THROW(database.execute("FPUSHBEFORE fl missing x"), CommandError);

    exec("LCREATE ll", "OK");
    exec("LPUSHTAIL ll a", "a");
    exec("LPUSHTAIL ll b", "b");
    exec("LPUSHBEFORE ll b x", "x");
    exec("LPUSHAFTER ll b y", "y");
    exec("LGET ll 2", "b");
    exec("LPRINTREV ll", "[y <-> b <-> x <-> a]");
    exec("LDELBEFORE ll b", "x");
    exec("LDELAFTER ll b", "y");
    exec("LDELVAL ll b", "b");
    exec("LPRINT ll", "[a]");
    exec("LREVERSE ll", "OK");
    exec("LPRINT ll", "[a]");
    exec("LDELHEAD ll", "a");
    LR3_CHECK_THROW(database.execute("LDELTAIL ll"), CommandError);
    LR3_CHECK_THROW(database.execute("LGET ll 5"), CommandError);
    exec("LPRINTREV ll", "[]");

    exec("SPUSH st one", "one");
    exec("SPUSH st two", "two");
    exec("SPEEK st", "two");
    exec("SPOP st", "two");
    exec("SPRINT st", "top -> [one]");
    exec("SPOP st", "one");
    LR3_CHECK_THROW(database.execute("SPOP st"), CommandError);
    LR3_CHECK_THROW(database.execute("SPEEK st"), CommandError);

    exec("QPUSH qu one", "one");
    exec("QPUSH qu two", "two");
    exec("QPEEK qu", "one");
    exec("QPOP qu", "one");
    exec("QPRINT qu", "front -> [two] -> back");
    exec("QPOP qu", "two");
    LR3_CHECK_THROW(database.execute("QPOP qu"), CommandError);
    LR3_CHECK_THROW(database.execute("QPEEK qu"), CommandError);

    exec("HCREATE ht 4", "OK");
    exec("HSET ht key value", "value");
    exec("HSET ht key updated", "updated");
    exec("HGET ht key", "updated");
    exec("HCONTAINS ht key", "TRUE");
    exec("HCONTAINS ht missing", "FALSE");
    exec("HLEN ht", "1");
    LR3_CHECK(database.execute("HSTAT ht").find("buckets=4") != std::string::npos);
    LR3_CHECK(database.execute("HPRINT ht").find("key: updated") != std::string::npos);
    exec("HDEL ht key", "TRUE");
    LR3_CHECK_THROW(database.execute("HGET ht key"), CommandError);
    LR3_CHECK_THROW(database.execute("HDEL ht key"), CommandError);
    exec("HSET ht persist value", "value");

    exec("CCREATE ct 4", "OK");
    exec("CSET ct key value", "value");
    exec("CGET ct key", "value");
    exec("CCONTAINS ct key", "TRUE");
    exec("CLEN ct", "1");
    LR3_CHECK(database.execute("CSTAT ct").find("capacity=4") != std::string::npos);
    LR3_CHECK(database.execute("CPRINT ct").find("key: value") != std::string::npos);
    exec("CDEL ct key", "TRUE");
    LR3_CHECK_THROW(database.execute("CDEL ct key"), CommandError);
    LR3_CHECK_THROW(database.execute("CGET ct key"), CommandError);

    exec("TINSERT tree a", "a");
    exec("TINSERT tree b", "b");
    exec("TINSERT tree c", "c");
    exec("TFIND tree b", "TRUE");
    exec("TFIND tree z", "FALSE");
    exec("TGET tree 1", "b");
    exec("TISCOMPLETE tree", "TRUE");
    exec("TISFULL tree", "TRUE");
    exec("TINORDER tree", "b a c");
    exec("TPREORDER tree", "a b c");
    exec("TPOSTORDER tree", "b c a");
    exec("TBFS tree", "a b c");
    exec("TPRINT tree", "[a, b, c]");
    exec("TBUILD tree2 1 2 3 # 5", "OK");
    exec("TISCOMPLETE tree2", "FALSE");
    exec("TISFULL tree2", "FALSE");
    exec("TGET tree2 1", "2");
    exec("TINORDER tree2", "2 5 1 3");
    LR3_CHECK_THROW(database.execute("TGET tree2 3"), CommandError);
    LR3_CHECK_THROW(database.execute("TGET tree 99"), CommandError);
    LR3_CHECK_THROW(database.execute("TINSERT tree"), CommandError);

    exec("FCREATE fl2", "OK");
    exec("FPUSHTAIL fl2 x", "x");
    exec("FPUSHTAIL fl2 y", "y");

    LR3_CHECK_EQ(database.execute("MCREATE arr 2"), "OK");
    LR3_CHECK_THROW(database.execute("HCREATE ht0 0"), CommandError);

    exec("MLEN arr", std::to_string(2));
    LR3_CHECK(database.recordCount() >= 9U);

    database.save(path);
    LR3_CHECK(std::filesystem::exists(path));
    LR3_CHECK(std::filesystem::file_size(path) > 0U);

    Database loaded;
    loaded.load(path);
    LR3_CHECK_EQ(loaded.recordCount(), database.recordCount());
    LR3_CHECK_EQ(loaded.changed(), false);
    LR3_CHECK_EQ(loaded.execute("MGET arr 0"), "a");
    LR3_CHECK_EQ(loaded.execute("HGET ht persist"), "value");
    LR3_CHECK_EQ(loaded.execute("TINORDER tree"), "b a c");
    LR3_CHECK_EQ(loaded.execute("FPRINT fl2"), "[x -> y]");
    LR3_CHECK_EQ(loaded.execute("LPRINT ll"), "[]");
    LR3_CHECK_EQ(loaded.execute("CSET ct key2 value2"), "value2");
    LR3_CHECK_EQ(loaded.changed(), true);

    loaded.save(path2);
    Database loadedAgain;
    loadedAgain.load(path2);
    LR3_CHECK_EQ(loadedAgain.execute("CGET ct key2"), "value2");
    LR3_CHECK_EQ(loadedAgain.execute("MPRINT arr"), "[a, b]");

    database.save(textPath, Format::Text);
    {
        std::ifstream textInput(textPath);
        std::string header;
        std::getline(textInput, header);
        LR3_CHECK(header.rfind("LR3TEXT", 0) == 0);
    }
    Database textLoaded;
    textLoaded.load(textPath, Format::Text);
    LR3_CHECK_EQ(textLoaded.execute("MGET arr 0"), "a");
    LR3_CHECK_EQ(textLoaded.execute("FPRINT fl2"), "[x -> y]");
    LR3_CHECK_EQ(textLoaded.execute("HGET ht persist"), "value");
    LR3_CHECK_EQ(textLoaded.execute("TINORDER tree"), "b a c");
    LR3_CHECK_EQ(textLoaded.changed(), false);
    Database textAutoLoaded;
    textAutoLoaded.load(textPath);
    LR3_CHECK_EQ(textAutoLoaded.execute("MGET arr 1"), "b");

    database.save(autoTextPath, Format::Auto);
    {
        std::ifstream textInput(autoTextPath);
        std::string header;
        std::getline(textInput, header);
        LR3_CHECK(header.rfind("LR3TEXT", 0) == 0);
    }
    Database autoTextLoaded;
    autoTextLoaded.load(autoTextPath);
    LR3_CHECK_EQ(autoTextLoaded.execute("MGET arr 0"), "a");

    Database moved = std::move(loadedAgain);
    LR3_CHECK_EQ(moved.recordCount(), database.recordCount());
    moved.clear();
    LR3_CHECK_EQ(moved.recordCount(), 0U);
    LR3_CHECK_EQ(moved.changed(), false);

    {
        std::ofstream empty(emptyPath, std::ios::binary);
    }
    Database emptyDatabase;
    emptyDatabase.load(emptyPath);
    LR3_CHECK_EQ(emptyDatabase.recordCount(), 0U);

    {
        std::ofstream broken(brokenPath, std::ios::binary);
        broken << "not a database";
    }
    Database brokenDatabase;
    LR3_CHECK_THROW(brokenDatabase.load(brokenPath), SerializationError);

    Database nonexistent;
    nonexistent.load(temporaryPath("nonexistent"));
    LR3_CHECK_EQ(nonexistent.recordCount(), 0U);
    LR3_CHECK_EQ(nonexistent.changed(), false);

    std::filesystem::remove(path);
    std::filesystem::remove(path2);
    std::filesystem::remove(textPath);
    std::filesystem::remove(autoTextPath);
    std::filesystem::remove(emptyPath);
    std::filesystem::remove(brokenPath);
}

#undef LR3_CHECK
#undef LR3_CHECK_EQ
#undef LR3_CHECK_THROW

}  // namespace

void arrayScenario() {
    arrayScenarioImpl();
}
void singlyListScenario() {
    singlyListScenarioImpl();
}
void doublyListScenario() {
    doublyListScenarioImpl();
}
void stackScenario() {
    stackScenarioImpl();
}
void queueScenario() {
    queueScenarioImpl();
}
void chainedHashScenario() {
    chainedHashScenarioImpl();
}
void cuckooHashScenario() {
    cuckooHashScenarioImpl();
}
void treeScenario() {
    treeScenarioImpl();
}
void serializationScenario() {
    serializationScenarioImpl();
}
void databaseScenario() {
    databaseScenarioImpl();
}

}  // namespace lr3::test
