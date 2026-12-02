#pragma once

#include <cstddef>
#include <optional>
#include <ostream>
#include <utility>
#include <vector>

#include "container.hpp"
#include "serialization.hpp"

namespace lr3 {

// Двусвязный список.
template <typename T>
class DoublyLinkedList final : public Container, public Serializable, public TextSerializable {
   public:
    DoublyLinkedList() = default;
    DoublyLinkedList(const DoublyLinkedList& other);
    DoublyLinkedList(DoublyLinkedList&& other) noexcept;
    DoublyLinkedList& operator=(const DoublyLinkedList& other);
    DoublyLinkedList& operator=(DoublyLinkedList&& other) noexcept;
    ~DoublyLinkedList() override;

    void pushFront(const T& value);
    void pushBack(const T& value);
    bool insertBefore(const T& reference, const T& value);
    bool insertAfter(const T& reference, const T& value);

    std::optional<T> popFront();
    std::optional<T> popBack();
    std::optional<T> removeBefore(const T& reference);
    std::optional<T> removeAfter(const T& reference);
    std::optional<T> removeValue(const T& value);

    [[nodiscard]] T* find(const T& value);
    [[nodiscard]] const T* find(const T& value) const;
    template <typename Predicate>
    [[nodiscard]] T* findIf(Predicate predicate);
    template <typename Predicate>
    [[nodiscard]] const T* findIf(Predicate predicate) const;
    template <typename Predicate>
    std::optional<T> removeIf(Predicate predicate);

    [[nodiscard]] bool get(std::size_t index, T& result) const;
    [[nodiscard]] T& front();
    [[nodiscard]] const T& front() const;
    [[nodiscard]] T& back();
    [[nodiscard]] const T& back() const;
    [[nodiscard]] std::size_t size() const noexcept override { return size_; }
    [[nodiscard]] bool empty() const noexcept override { return head_ == nullptr; }
    [[nodiscard]] std::vector<T> toVector() const;
    [[nodiscard]] std::vector<T> toVectorReverse() const;
    void reverse();
    void clear() noexcept override;

    [[nodiscard]] std::string typeName() const override { return "DoublyLinkedList"; }
    void print(std::ostream& out) const override;
    void printReverse(std::ostream& out) const;
    void serialize(BinaryWriter& writer) const override;
    void deserialize(BinaryReader& reader) override;
    void serializeText(std::ostream& out) const override;
    void deserializeText(std::istream& in) override;

   private:
    struct Node {
        explicit Node(const T& v) : value(v) {}
        explicit Node(T&& v) : value(std::move(v)) {}

        T value;
        Node* prev = nullptr;
        Node* next = nullptr;
    };

    Node* head_ = nullptr;
    Node* tail_ = nullptr;
    std::size_t size_ = 0;

    std::optional<T> removeNode(Node* node);
    template <typename Predicate>
    [[nodiscard]] Node* findNodeIf(Predicate predicate);
    template <typename Predicate>
    [[nodiscard]] const Node* findNodeIf(Predicate predicate) const;
    void resetAfterMove() noexcept;
};

}  // namespace lr3

#include "dlist.tpp"
