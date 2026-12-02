#pragma once

#include <algorithm>
#include <limits>
#include <utility>

namespace lr3 {

template <typename T>
Array<T>::Array(std::size_t initialCapacity)
    : data_(std::make_unique<T[]>(initialCapacity == 0 ? 1 : initialCapacity)),
      size_(0),
      capacity_(initialCapacity == 0 ? 1 : initialCapacity) {}

template <typename T>
Array<T>::Array(const Array& other)
    : data_(std::make_unique<T[]>(other.capacity_)),
      size_(other.size_),
      capacity_(other.capacity_) {
    std::copy(other.data_.get(), other.data_.get() + other.size_, data_.get());
}

template <typename T>
Array<T>::Array(Array&& other) noexcept
    : data_(std::move(other.data_)), size_(other.size_), capacity_(other.capacity_) {
    other.size_ = 0;
    other.capacity_ = 0;
}

template <typename T>
Array<T>& Array<T>::operator=(const Array& other) {
    if (this == &other) {
        return *this;
    }
    Array copy(other);
    *this = std::move(copy);
    return *this;
}

template <typename T>
Array<T>& Array<T>::operator=(Array&& other) noexcept {
    if (this != &other) {
        data_ = std::move(other.data_);
        size_ = other.size_;
        capacity_ = other.capacity_;
        other.size_ = 0;
        other.capacity_ = 0;
    }
    return *this;
}

template <typename T>
void Array<T>::grow() {
    ensureCapacity(capacity_ == 0 ? 1 : capacity_ * 2);
}

template <typename T>
void Array<T>::ensureCapacity(std::size_t required) {
    if (required <= capacity_) {
        return;
    }
    std::size_t newCapacity = capacity_ == 0 ? 1 : capacity_;
    while (newCapacity < required) {
        if (newCapacity > std::numeric_limits<std::size_t>::max() / 2) {
            newCapacity = required;
            break;
        }
        newCapacity *= 2;
    }
    auto newData = std::make_unique<T[]>(newCapacity);
    std::move(data_.get(), data_.get() + size_, newData.get());
    data_ = std::move(newData);
    capacity_ = newCapacity;
}

template <typename T>
void Array<T>::pushBack(const T& value) {
    if (size_ == capacity_) {
        grow();
    }
    data_[size_] = value;
    ++size_;
}

template <typename T>
void Array<T>::pushBack(T&& value) {
    if (size_ == capacity_) {
        grow();
    }
    data_[size_] = std::move(value);
    ++size_;
}

template <typename T>
bool Array<T>::insertAt(std::size_t index, const T& value) {
    if (index > size_) {
        return false;
    }
    if (size_ == capacity_) {
        grow();
    }
    for (std::size_t i = size_; i > index; --i) {
        data_[i] = std::move(data_[i - 1]);
    }
    data_[index] = value;
    ++size_;
    return true;
}

template <typename T>
bool Array<T>::insertAt(std::size_t index, T&& value) {
    if (index > size_) {
        return false;
    }
    if (size_ == capacity_) {
        grow();
    }
    for (std::size_t i = size_; i > index; --i) {
        data_[i] = std::move(data_[i - 1]);
    }
    data_[index] = std::move(value);
    ++size_;
    return true;
}

template <typename T>
bool Array<T>::getAt(std::size_t index, T& result) const {
    if (index >= size_) {
        return false;
    }
    result = data_[index];
    return true;
}

template <typename T>
const T& Array<T>::at(std::size_t index) const {
    if (index >= size_) {
        throw std::out_of_range("Array::at: index out of range");
    }
    return data_[index];
}

template <typename T>
T& Array<T>::at(std::size_t index) {
    if (index >= size_) {
        throw std::out_of_range("Array::at: index out of range");
    }
    return data_[index];
}

template <typename T>
bool Array<T>::setAt(std::size_t index, const T& value) {
    if (index >= size_) {
        return false;
    }
    data_[index] = value;
    return true;
}

template <typename T>
bool Array<T>::setAt(std::size_t index, T&& value) {
    if (index >= size_) {
        return false;
    }
    data_[index] = std::move(value);
    return true;
}

template <typename T>
bool Array<T>::removeAt(std::size_t index) {
    if (index >= size_) {
        return false;
    }
    for (std::size_t i = index; i + 1 < size_; ++i) {
        data_[i] = std::move(data_[i + 1]);
    }
    data_[size_ - 1] = T{};
    --size_;
    return true;
}

template <typename T>
void Array<T>::clear() noexcept {
    for (std::size_t i = 0; i < size_; ++i) {
        data_[i] = T{};
    }
    size_ = 0;
}

template <typename T>
void Array<T>::print(std::ostream& out) const {
    out << '[';
    for (std::size_t i = 0; i < size_; ++i) {
        if (i > 0) {
            out << ", ";
        }
        out << data_[i];
    }
    out << ']';
}

template <typename T>
void Array<T>::serialize(BinaryWriter& writer) const {
    writer.writeU64(static_cast<std::uint64_t>(size_));
    for (std::size_t i = 0; i < size_; ++i) {
        writeValue(writer, data_[i]);
    }
}

template <typename T>
void Array<T>::deserialize(BinaryReader& reader) {
    const auto count = reader.readU64();
    if (count > 100'000'000ULL) {
        throw SerializationError("Array: element count is too large");
    }
    const auto newSize = static_cast<std::size_t>(count);
    Array restored(newSize == 0 ? 1 : newSize);
    for (std::size_t i = 0; i < newSize; ++i) {
        restored.pushBack(readValue<T>(reader));
    }
    *this = std::move(restored);
}

template <typename T>
void Array<T>::serializeText(std::ostream& out) const {
    out << size_ << ' ';
    for (std::size_t i = 0; i < size_; ++i) {
        writeTextValue(out, data_[i]);
        out << ' ';
    }
}

template <typename T>
void Array<T>::deserializeText(std::istream& in) {
    std::size_t count = 0;
    in >> count;
    if (!in || count > 100'000'000ULL) {
        throw SerializationError("Array: invalid text element count");
    }
    Array restored(count == 0 ? 1 : count);
    for (std::size_t i = 0; i < count; ++i) {
        restored.pushBack(readTextValue<T>(in));
    }
    *this = std::move(restored);
}

template <typename T>
std::vector<T> Array<T>::toVector() const {
    return std::vector<T>(begin(), end());
}

}  // namespace lr3
