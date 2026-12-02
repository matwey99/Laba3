#pragma once

#include <cstddef>
#include <memory>
#include <ostream>
#include <stdexcept>
#include <type_traits>
#include <vector>

#include "container.hpp"
#include "serialization.hpp"

namespace lr3 {

// Динамический массив.
template <typename T>
class Array final : public Container, public Serializable, public TextSerializable {
    static_assert(std::is_default_constructible_v<T>,
                  "Array<T> requires default-constructible T for internal storage");

   public:
    explicit Array(std::size_t initialCapacity = 4);
    Array(const Array& other);
    Array(Array&& other) noexcept;
    Array& operator=(const Array& other);
    Array& operator=(Array&& other) noexcept;
    ~Array() override = default;

    void pushBack(const T& value);
    void pushBack(T&& value);
    bool insertAt(std::size_t index, const T& value);
    bool insertAt(std::size_t index, T&& value);
    bool getAt(std::size_t index, T& result) const;
    [[nodiscard]] const T& at(std::size_t index) const;
    [[nodiscard]] T& at(std::size_t index);
    bool setAt(std::size_t index, const T& value);
    bool setAt(std::size_t index, T&& value);
    bool removeAt(std::size_t index);

    [[nodiscard]] std::size_t size() const noexcept override { return size_; }
    [[nodiscard]] bool empty() const noexcept override { return size_ == 0; }
    [[nodiscard]] std::size_t capacity() const noexcept { return capacity_; }
    void clear() noexcept override;

    [[nodiscard]] std::string typeName() const override { return "Array"; }
    void print(std::ostream& out) const override;
    void serialize(BinaryWriter& writer) const override;
    void deserialize(BinaryReader& reader) override;
    void serializeText(std::ostream& out) const override;
    void deserializeText(std::istream& in) override;

    [[nodiscard]] T* begin() noexcept { return data_.get(); }
    [[nodiscard]] T* end() noexcept { return data_.get() + size_; }
    [[nodiscard]] const T* begin() const noexcept { return data_.get(); }
    [[nodiscard]] const T* end() const noexcept { return data_.get() + size_; }

    [[nodiscard]] std::vector<T> toVector() const;

   private:
    std::unique_ptr<T[]> data_;
    std::size_t size_ = 0;
    std::size_t capacity_ = 0;

    void grow();
    void ensureCapacity(std::size_t required);
};

}  // namespace lr3

#include "array.tpp"
