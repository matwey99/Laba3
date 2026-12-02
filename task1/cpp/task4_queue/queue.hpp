#pragma once

#include <cstddef>
#include <ostream>
#include <stdexcept>
#include <vector>

#include "container.hpp"
#include "serialization.hpp"
#include "slist.hpp"

namespace lr3 {

// Очередь на односвязном списке.
template <typename T>
class Queue final : public Container, public Serializable, public TextSerializable {
   public:
    Queue() = default;

    void push(const T& value) { data_.pushBack(value); }
    void push(T&& value) { data_.pushBack(std::move(value)); }
    T pop();
    bool tryPop(T& result);
    [[nodiscard]] T& front();
    [[nodiscard]] const T& front() const;
    [[nodiscard]] T& back();
    [[nodiscard]] const T& back() const;
    [[nodiscard]] const T& peek() const { return front(); }

    [[nodiscard]] std::size_t size() const noexcept override { return data_.size(); }
    [[nodiscard]] bool empty() const noexcept override { return data_.empty(); }
    void clear() noexcept override { data_.clear(); }

    [[nodiscard]] std::string typeName() const override { return "Queue"; }
    void print(std::ostream& out) const override;
    void serialize(BinaryWriter& writer) const override;
    void deserialize(BinaryReader& reader) override;
    void serializeText(std::ostream& out) const override;
    void deserializeText(std::istream& in) override;

   private:
    SinglyLinkedList<T> data_;
};

}  // namespace lr3

#include "queue.tpp"
