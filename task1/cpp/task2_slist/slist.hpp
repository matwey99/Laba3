#pragma once

#include <cstddef>
#include <memory>
#include <optional>
#include <ostream>
#include <utility>
#include <vector>

#include "container.hpp"
#include "serialization.hpp"

namespace lr3 {

// Односвязный список.
template <typename T>
class SinglyLinkedList final : public Container, public Serializable, public TextSerializable {
   public:
    SinglyLinkedList() = default;
    SinglyLinkedList(const SinglyLinkedList& other);
    SinglyLinkedList(SinglyLinkedList&& other) noexcept;
    SinglyLinkedList& operator=(const SinglyLinkedList& other);
    SinglyLinkedList& operator=(SinglyLinkedList&& other) noexcept;
    ~SinglyLinkedList() override;

    void pushFront(const T& value);
    void pushFront(T&& value);
    void pushBack(const T& value);
    void pushBack(T&& value);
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
    void reverse();
    void clear() noexcept override;

    [[nodiscard]] std::string typeName() const override { return "SinglyLinkedList"; }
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
        std::unique_ptr<Node> next;
    };

    std::unique_ptr<Node> head_;
    Node* tail_ = nullptr;
    std::size_t size_ = 0;

    [[nodiscard]] Node* nodeBefore(const Node* target);
    template <typename Predicate>
    [[nodiscard]] Node* findNodeIf(Predicate predicate);
    template <typename Predicate>
    [[nodiscard]] const Node* findNodeIf(Predicate predicate) const;
    void resetAfterMove() noexcept;
};

}  // namespace lr3

#include "slist.tpp"
