#pragma once

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace lr3 {

template <typename T>
SinglyLinkedList<T>::SinglyLinkedList(const SinglyLinkedList& other) {
    for (const auto& value : other.toVector()) {
        pushBack(value);
    }
}

template <typename T>
SinglyLinkedList<T>::SinglyLinkedList(SinglyLinkedList&& other) noexcept
    : head_(std::move(other.head_)), tail_(other.tail_), size_(other.size_) {
    other.resetAfterMove();
}

template <typename T>
SinglyLinkedList<T>& SinglyLinkedList<T>::operator=(const SinglyLinkedList& other) {
    if (this != &other) {
        SinglyLinkedList copy(other);
        *this = std::move(copy);
    }
    return *this;
}

template <typename T>
SinglyLinkedList<T>& SinglyLinkedList<T>::operator=(SinglyLinkedList&& other) noexcept {
    if (this != &other) {
        head_ = std::move(other.head_);
        tail_ = other.tail_;
        size_ = other.size_;
        other.resetAfterMove();
    }
    return *this;
}

template <typename T>
SinglyLinkedList<T>::~SinglyLinkedList() {
    clear();
}

template <typename T>
void SinglyLinkedList<T>::resetAfterMove() noexcept {
    tail_ = nullptr;
    size_ = 0;
}

template <typename T>
void SinglyLinkedList<T>::pushFront(const T& value) {
    auto node = std::make_unique<Node>(value);
    node->next = std::move(head_);
    head_ = std::move(node);
    if (tail_ == nullptr) {
        tail_ = head_.get();
    }
    ++size_;
}

template <typename T>
void SinglyLinkedList<T>::pushFront(T&& value) {
    auto node = std::make_unique<Node>(std::move(value));
    node->next = std::move(head_);
    head_ = std::move(node);
    if (tail_ == nullptr) {
        tail_ = head_.get();
    }
    ++size_;
}

template <typename T>
void SinglyLinkedList<T>::pushBack(const T& value) {
    auto node = std::make_unique<Node>(value);
    Node* raw = node.get();
    if (tail_ == nullptr) {
        head_ = std::move(node);
    } else {
        tail_->next = std::move(node);
    }
    tail_ = raw;
    ++size_;
}

template <typename T>
void SinglyLinkedList<T>::pushBack(T&& value) {
    auto node = std::make_unique<Node>(std::move(value));
    Node* raw = node.get();
    if (tail_ == nullptr) {
        head_ = std::move(node);
    } else {
        tail_->next = std::move(node);
    }
    tail_ = raw;
    ++size_;
}

template <typename T>
typename SinglyLinkedList<T>::Node* SinglyLinkedList<T>::nodeBefore(const Node* target) {
    if (target == nullptr || head_.get() == target) {
        return nullptr;
    }
    for (Node* current = head_.get(); current != nullptr; current = current->next.get()) {
        if (current->next.get() == target) {
            return current;
        }
    }
    return nullptr;
}

template <typename T>
bool SinglyLinkedList<T>::insertBefore(const T& reference, const T& value) {
    Node* target = findNodeIf([&reference](const T& item) { return item == reference; });
    if (target == nullptr) {
        return false;
    }
    if (target == head_.get()) {
        pushFront(value);
        return true;
    }
    Node* previous = nodeBefore(target);
    if (previous == nullptr) {
        return false;
    }
    auto node = std::make_unique<Node>(value);
    node->next = std::move(previous->next);
    previous->next = std::move(node);
    ++size_;
    return true;
}

template <typename T>
bool SinglyLinkedList<T>::insertAfter(const T& reference, const T& value) {
    Node* target = findNodeIf([&reference](const T& item) { return item == reference; });
    if (target == nullptr) {
        return false;
    }
    auto node = std::make_unique<Node>(value);
    node->next = std::move(target->next);
    target->next = std::move(node);
    if (target == tail_) {
        tail_ = target->next.get();
    }
    ++size_;
    return true;
}

template <typename T>
std::optional<T> SinglyLinkedList<T>::popFront() {
    if (head_ == nullptr) {
        return std::nullopt;
    }
    T value = std::move(head_->value);
    head_ = std::move(head_->next);
    if (head_ == nullptr) {
        tail_ = nullptr;
    }
    --size_;
    return value;
}

template <typename T>
std::optional<T> SinglyLinkedList<T>::popBack() {
    if (head_ == nullptr) {
        return std::nullopt;
    }
    if (head_.get() == tail_) {
        return popFront();
    }
    Node* previous = head_.get();
    while (previous->next.get() != tail_) {
        previous = previous->next.get();
    }
    T value = std::move(tail_->value);
    previous->next.reset();
    tail_ = previous;
    --size_;
    return value;
}

template <typename T>
std::optional<T> SinglyLinkedList<T>::removeBefore(const T& reference) {
    Node* target = findNodeIf([&reference](const T& item) { return item == reference; });
    if (target == nullptr || target == head_.get()) {
        return std::nullopt;
    }
    Node* previous = nodeBefore(target);
    if (previous == nullptr) {
        return std::nullopt;
    }
    T removed = std::move(previous->value);
    if (previous == head_.get()) {
        head_ = std::move(previous->next);
    } else {
        Node* beforePrevious = nodeBefore(previous);
        if (beforePrevious == nullptr) {
            return std::nullopt;
        }
        beforePrevious->next = std::move(previous->next);
    }
    --size_;
    return removed;
}

template <typename T>
std::optional<T> SinglyLinkedList<T>::removeAfter(const T& reference) {
    Node* target = findNodeIf([&reference](const T& item) { return item == reference; });
    if (target == nullptr || target->next == nullptr) {
        return std::nullopt;
    }
    Node* removedNode = target->next.get();
    const bool removedTail = (removedNode == tail_);
    T removed = std::move(removedNode->value);
    target->next = std::move(removedNode->next);
    if (removedTail) {
        tail_ = target;
    }
    --size_;
    return removed;
}

template <typename T>
std::optional<T> SinglyLinkedList<T>::removeValue(const T& value) {
    return removeIf([&value](const T& item) { return item == value; });
}

template <typename T>
template <typename Predicate>
std::optional<T> SinglyLinkedList<T>::removeIf(Predicate predicate) {
    Node* previous = nullptr;
    Node* current = head_.get();
    while (current != nullptr) {
        if (predicate(current->value)) {
            const bool removedTail = (current == tail_);
            T removed = std::move(current->value);
            if (previous == nullptr) {
                head_ = std::move(current->next);
            } else {
                previous->next = std::move(current->next);
            }
            if (removedTail) {
                tail_ = previous;
            }
            --size_;
            return removed;
        }
        previous = current;
        current = current->next.get();
    }
    return std::nullopt;
}

template <typename T>
T* SinglyLinkedList<T>::find(const T& value) {
    return findIf([&value](const T& item) { return item == value; });
}

template <typename T>
const T* SinglyLinkedList<T>::find(const T& value) const {
    return findIf([&value](const T& item) { return item == value; });
}

template <typename T>
template <typename Predicate>
T* SinglyLinkedList<T>::findIf(Predicate predicate) {
    Node* node = findNodeIf(predicate);
    return node == nullptr ? nullptr : &node->value;
}

template <typename T>
template <typename Predicate>
const T* SinglyLinkedList<T>::findIf(Predicate predicate) const {
    const Node* node = findNodeIf(predicate);
    return node == nullptr ? nullptr : &node->value;
}

template <typename T>
template <typename Predicate>
typename SinglyLinkedList<T>::Node* SinglyLinkedList<T>::findNodeIf(Predicate predicate) {
    for (Node* current = head_.get(); current != nullptr; current = current->next.get()) {
        if (predicate(current->value)) {
            return current;
        }
    }
    return nullptr;
}

template <typename T>
template <typename Predicate>
const typename SinglyLinkedList<T>::Node* SinglyLinkedList<T>::findNodeIf(
    Predicate predicate) const {
    for (const Node* current = head_.get(); current != nullptr; current = current->next.get()) {
        if (predicate(current->value)) {
            return current;
        }
    }
    return nullptr;
}

template <typename T>
bool SinglyLinkedList<T>::get(std::size_t index, T& result) const {
    if (index >= size_) {
        return false;
    }
    const Node* current = head_.get();
    for (std::size_t i = 0; i < index; ++i) {
        current = current->next.get();
    }
    result = current->value;
    return true;
}

template <typename T>
T& SinglyLinkedList<T>::front() {
    if (head_ == nullptr) {
        throw std::out_of_range("SinglyLinkedList::front: list is empty");
    }
    return head_->value;
}

template <typename T>
const T& SinglyLinkedList<T>::front() const {
    if (head_ == nullptr) {
        throw std::out_of_range("SinglyLinkedList::front: list is empty");
    }
    return head_->value;
}

template <typename T>
T& SinglyLinkedList<T>::back() {
    if (tail_ == nullptr) {
        throw std::out_of_range("SinglyLinkedList::back: list is empty");
    }
    return tail_->value;
}

template <typename T>
const T& SinglyLinkedList<T>::back() const {
    if (tail_ == nullptr) {
        throw std::out_of_range("SinglyLinkedList::back: list is empty");
    }
    return tail_->value;
}

template <typename T>
std::vector<T> SinglyLinkedList<T>::toVector() const {
    std::vector<T> result;
    result.reserve(size_);
    for (const Node* current = head_.get(); current != nullptr; current = current->next.get()) {
        result.push_back(current->value);
    }
    return result;
}

template <typename T>
void SinglyLinkedList<T>::reverse() {
    SinglyLinkedList reversed;
    while (!empty()) {
        reversed.pushFront(*popFront());
    }
    *this = std::move(reversed);
}

template <typename T>
void SinglyLinkedList<T>::clear() noexcept {
    while (head_ != nullptr) {
        head_ = std::move(head_->next);
    }
    tail_ = nullptr;
    size_ = 0;
}

template <typename T>
void SinglyLinkedList<T>::print(std::ostream& out) const {
    out << '[';
    bool first = true;
    for (const Node* current = head_.get(); current != nullptr; current = current->next.get()) {
        if (!first) {
            out << " -> ";
        }
        out << current->value;
        first = false;
    }
    out << ']';
}

template <typename T>
void SinglyLinkedList<T>::printReverse(std::ostream& out) const {
    const auto values = toVector();
    out << '[';
    for (std::size_t i = values.size(); i > 0; --i) {
        if (i != values.size()) {
            out << " -> ";
        }
        out << values[i - 1];
    }
    out << ']';
}

template <typename T>
void SinglyLinkedList<T>::serialize(BinaryWriter& writer) const {
    writer.writeU64(static_cast<std::uint64_t>(size_));
    for (const Node* current = head_.get(); current != nullptr; current = current->next.get()) {
        writeValue(writer, current->value);
    }
}

template <typename T>
void SinglyLinkedList<T>::deserialize(BinaryReader& reader) {
    const auto count = reader.readU64();
    if (count > 100'000'000ULL) {
        throw SerializationError("SinglyLinkedList: element count is too large");
    }
    SinglyLinkedList restored;
    for (std::uint64_t i = 0; i < count; ++i) {
        restored.pushBack(readValue<T>(reader));
    }
    *this = std::move(restored);
}

template <typename T>
void SinglyLinkedList<T>::serializeText(std::ostream& out) const {
    out << size_ << ' ';
    for (const Node* current = head_.get(); current != nullptr; current = current->next.get()) {
        writeTextValue(out, current->value);
        out << ' ';
    }
}

template <typename T>
void SinglyLinkedList<T>::deserializeText(std::istream& in) {
    std::size_t count = 0;
    in >> count;
    if (!in || count > 100'000'000ULL) {
        throw SerializationError("SinglyLinkedList: invalid text element count");
    }
    SinglyLinkedList restored;
    for (std::size_t i = 0; i < count; ++i) {
        restored.pushBack(readTextValue<T>(in));
    }
    *this = std::move(restored);
}

}  // namespace lr3
