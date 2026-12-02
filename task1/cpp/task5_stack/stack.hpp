#pragma once

#include <cstddef>
#include <ostream>
#include <stdexcept>
#include <vector>

#include "container.hpp"
#include "serialization.hpp"
#include "slist.hpp"

namespace lr3 {

// Стек на односвязном списке.
template <typename T>
class Stack final : public Container, public Serializable, public TextSerializable {
   public:
    Stack() = default;

    void push(const T& value) { data_.pushFront(value); }
    void push(T&& value) { data_.pushFront(std::move(value)); }
    T pop();
    bool tryPop(T& result);
    [[nodiscard]] T& top();
    [[nodiscard]] const T& top() const;
    [[nodiscard]] const T& peek() const { return top(); }

    [[nodiscard]] std::size_t size() const noexcept override { return data_.size(); }
    [[nodiscard]] bool empty() const noexcept override { return data_.empty(); }
    void clear() noexcept override { data_.clear(); }

    [[nodiscard]] std::string typeName() const override { return "Stack"; }
    void print(std::ostream& out) const override;
    void serialize(BinaryWriter& writer) const override;
    void deserialize(BinaryReader& reader) override;
    void serializeText(std::ostream& out) const override;
    void deserializeText(std::istream& in) override;

   private:
    SinglyLinkedList<T> data_;
};

}  // namespace lr3

#include "stack.tpp"
