#pragma once

#include <stdexcept>
#include <utility>

namespace lr3 {

template <typename T>
DoublyLinkedList<T>::DoublyLinkedList(const DoublyLinkedList& other) {
    for (const auto& value : other.toVector()) {
        pushBack(value);
    }
}

template <typename T>
DoublyLinkedList<T>::DoublyLinkedList(DoublyLinkedList&& other) noexcept
    : head_(other.head_), tail_(other.tail_), size_(other.size_) {
    other.resetAfterMove();
}

template <typename T>
DoublyLinkedList<T>& DoublyLinkedList<T>::operator=(const DoublyLinkedList& other) {
    if (this != &other) {
        DoublyLinkedList copy(other);
        *this = std::move(copy);
    }
    return *this;
}

template <typename T>
DoublyLinkedList<T>& DoublyLinkedList<T>::operator=(DoublyLinkedList&& other) noexcept {
    if (this != &other) {
        clear();
        head_ = other.head_;
        tail_ = other.tail_;
        size_ = other.size_;
        other.resetAfterMove();
    }
    return *this;
}

template <typename T>
DoublyLinkedList<T>::~DoublyLinkedList() {
    clear();
}

template <typename T>
void DoublyLinkedList<T>::resetAfterMove() noexcept {
    head_ = nullptr;
    tail_ = nullptr;
    size_ = 0;
}

template <typename T>
void DoublyLinkedList<T>::pushFront(const T& value) {
    Node* node = new Node(value);
    node->next = head_;
    if (head_ != nullptr) {
        head_->prev = node;
    } else {
        tail_ = node;
    }
    head_ = node;
    ++size_;
}

template <typename T>
void DoublyLinkedList<T>::pushBack(const T& value) {
    Node* node = new Node(value);
    node->prev = tail_;
    if (tail_ != nullptr) {
        tail_->next = node;
    } else {
        head_ = node;
    }
    tail_ = node;
    ++size_;
}

template <typename T>
bool DoublyLinkedList<T>::insertBefore(const T& reference, const T& value) {
    Node* target = findNodeIf([&reference](const T& item) { return item == reference; });
    if (target == nullptr) {
        return false;
    }
    Node* node = new Node(value);
    node->prev = target->prev;
    node->next = target;
    if (target->prev != nullptr) {
        target->prev->next = node;
    } else {
        head_ = node;
    }
    target->prev = node;
    ++size_;
    return true;
}

template <typename T>
bool DoublyLinkedList<T>::insertAfter(const T& reference, const T& value) {
    Node* target = findNodeIf([&reference](const T& item) { return item == reference; });
    if (target == nullptr) {
        return false;
    }
    Node* node = new Node(value);
    node->prev = target;
    node->next = target->next;
    if (target->next != nullptr) {
        target->next->prev = node;
    } else {
        tail_ = node;
    }
    target->next = node;
    ++size_;
    return true;
}

template <typename T>
std::optional<T> DoublyLinkedList<T>::popFront() {
    return removeNode(head_);
}

template <typename T>
std::optional<T> DoublyLinkedList<T>::popBack() {
    return removeNode(tail_);
}

template <typename T>
std::optional<T> DoublyLinkedList<T>::removeNode(Node* node) {
    if (node == nullptr) {
        return std::nullopt;
    }
    if (node->prev != nullptr) {
        node->prev->next = node->next;
    } else {
        head_ = node->next;
    }
    if (node->next != nullptr) {
        node->next->prev = node->prev;
    } else {
        tail_ = node->prev;
    }
    T value = std::move(node->value);
    delete node;
    --size_;
    return value;
}

template <typename T>
std::optional<T> DoublyLinkedList<T>::removeBefore(const T& reference) {
    Node* target = findNodeIf([&reference](const T& item) { return item == reference; });
    if (target == nullptr || target->prev == nullptr) {
        return std::nullopt;
    }
    return removeNode(target->prev);
}

template <typename T>
std::optional<T> DoublyLinkedList<T>::removeAfter(const T& reference) {
    Node* target = findNodeIf([&reference](const T& item) { return item == reference; });
    if (target == nullptr || target->next == nullptr) {
        return std::nullopt;
    }
    return removeNode(target->next);
}

template <typename T>
std::optional<T> DoublyLinkedList<T>::removeValue(const T& value) {
    return removeIf([&value](const T& item) { return item == value; });
}

template <typename T>
template <typename Predicate>
std::optional<T> DoublyLinkedList<T>::removeIf(Predicate predicate) {
    for (Node* current = head_; current != nullptr; current = current->next) {
        if (predicate(current->value)) {
            return removeNode(current);
        }
    }
    return std::nullopt;
}

template <typename T>
T* DoublyLinkedList<T>::find(const T& value) {
    return findIf([&value](const T& item) { return item == value; });
}

template <typename T>
const T* DoublyLinkedList<T>::find(const T& value) const {
    return findIf([&value](const T& item) { return item == value; });
}

template <typename T>
template <typename Predicate>
T* DoublyLinkedList<T>::findIf(Predicate predicate) {
    Node* node = findNodeIf(predicate);
    return node == nullptr ? nullptr : &node->value;
}

template <typename T>
template <typename Predicate>
const T* DoublyLinkedList<T>::findIf(Predicate predicate) const {
    const Node* node = findNodeIf(predicate);
    return node == nullptr ? nullptr : &node->value;
}

template <typename T>
template <typename Predicate>
typename DoublyLinkedList<T>::Node* DoublyLinkedList<T>::findNodeIf(Predicate predicate) {
    for (Node* current = head_; current != nullptr; current = current->next) {
        if (predicate(current->value)) {
            return current;
        }
    }
    return nullptr;
}

template <typename T>
template <typename Predicate>
const typename DoublyLinkedList<T>::Node* DoublyLinkedList<T>::findNodeIf(
    Predicate predicate) const {
    for (const Node* current = head_; current != nullptr; current = current->next) {
        if (predicate(current->value)) {
            return current;
        }
    }
    return nullptr;
}

template <typename T>
bool DoublyLinkedList<T>::get(std::size_t index, T& result) const {
    if (index >= size_) {
        return false;
    }
    const Node* current = head_;
    for (std::size_t i = 0; i < index; ++i) {
        current = current->next;
    }
    result = current->value;
    return true;
}

template <typename T>
T& DoublyLinkedList<T>::front() {
    if (head_ == nullptr) {
        throw std::out_of_range("DoublyLinkedList::front: list is empty");
    }
    return head_->value;
}

template <typename T>
const T& DoublyLinkedList<T>::front() const {
    if (head_ == nullptr) {
        throw std::out_of_range("DoublyLinkedList::front: list is empty");
    }
    return head_->value;
}

template <typename T>
T& DoublyLinkedList<T>::back() {
    if (tail_ == nullptr) {
        throw std::out_of_range("DoublyLinkedList::back: list is empty");
    }
    return tail_->value;
}

template <typename T>
const T& DoublyLinkedList<T>::back() const {
    if (tail_ == nullptr) {
        throw std::out_of_range("DoublyLinkedList::back: list is empty");
    }
    return tail_->value;
}

template <typename T>
std::vector<T> DoublyLinkedList<T>::toVector() const {
    std::vector<T> result;
    result.reserve(size_);
    for (const Node* current = head_; current != nullptr; current = current->next) {
        result.push_back(current->value);
    }
    return result;
}

template <typename T>
std::vector<T> DoublyLinkedList<T>::toVectorReverse() const {
    std::vector<T> result;
    result.reserve(size_);
    for (const Node* current = tail_; current != nullptr; current = current->prev) {
        result.push_back(current->value);
    }
    return result;
}

template <typename T>
void DoublyLinkedList<T>::reverse() {
    Node* current = head_;
    while (current != nullptr) {
        Node* next = current->next;
        std::swap(current->prev, current->next);
        current = next;
    }
    std::swap(head_, tail_);
}

template <typename T>
void DoublyLinkedList<T>::clear() noexcept {
    Node* current = head_;
    while (current != nullptr) {
        Node* next = current->next;
        delete current;
        current = next;
    }
    head_ = nullptr;
    tail_ = nullptr;
    size_ = 0;
}

template <typename T>
void DoublyLinkedList<T>::print(std::ostream& out) const {
    out << '[';
    bool first = true;
    for (const Node* current = head_; current != nullptr; current = current->next) {
        if (!first) {
            out << " <-> ";
        }
        out << current->value;
        first = false;
    }
    out << ']';
}

template <typename T>
void DoublyLinkedList<T>::printReverse(std::ostream& out) const {
    out << '[';
    bool first = true;
    for (const Node* current = tail_; current != nullptr; current = current->prev) {
        if (!first) {
            out << " <-> ";
        }
        out << current->value;
        first = false;
    }
    out << ']';
}

template <typename T>
void DoublyLinkedList<T>::serialize(BinaryWriter& writer) const {
    writer.writeU64(static_cast<std::uint64_t>(size_));
    for (const Node* current = head_; current != nullptr; current = current->next) {
        writeValue(writer, current->value);
    }
}

template <typename T>
void DoublyLinkedList<T>::deserialize(BinaryReader& reader) {
    const auto count = reader.readU64();
    if (count > 100'000'000ULL) {
        throw SerializationError("DoublyLinkedList: element count is too large");
    }
    DoublyLinkedList restored;
    for (std::uint64_t i = 0; i < count; ++i) {
        restored.pushBack(readValue<T>(reader));
    }
    *this = std::move(restored);
}

template <typename T>
void DoublyLinkedList<T>::serializeText(std::ostream& out) const {
    out << size_ << ' ';
    for (const Node* current = head_; current != nullptr; current = current->next) {
        writeTextValue(out, current->value);
        out << ' ';
    }
}

template <typename T>
void DoublyLinkedList<T>::deserializeText(std::istream& in) {
    std::size_t count = 0;
    in >> count;
    if (!in || count > 100'000'000ULL) {
        throw SerializationError("DoublyLinkedList: invalid text element count");
    }
    DoublyLinkedList restored;
    for (std::size_t i = 0; i < count; ++i) {
        restored.pushBack(readTextValue<T>(in));
    }
    *this = std::move(restored);
}

}  // namespace lr3
