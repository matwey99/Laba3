#pragma once

#include <stdexcept>
#include <utility>

namespace lr3 {

template <typename T>
T Queue<T>::pop() {
    T result{};
    if (!tryPop(result)) {
        throw std::underflow_error("Queue::pop: queue is empty");
    }
    return result;
}

template <typename T>
bool Queue<T>::tryPop(T& result) {
    auto value = data_.popFront();
    if (!value.has_value()) {
        return false;
    }
    result = std::move(*value);
    return true;
}

template <typename T>
T& Queue<T>::front() {
    return data_.front();
}

template <typename T>
const T& Queue<T>::front() const {
    return data_.front();
}

template <typename T>
T& Queue<T>::back() {
    return data_.back();
}

template <typename T>
const T& Queue<T>::back() const {
    return data_.back();
}

template <typename T>
void Queue<T>::print(std::ostream& out) const {
    out << "front -> ";
    data_.print(out);
    out << " -> back";
}

template <typename T>
void Queue<T>::serialize(BinaryWriter& writer) const {
    const auto values = data_.toVector();
    writer.writeU64(static_cast<std::uint64_t>(values.size()));
    for (const auto& value : values) {
        writeValue(writer, value);
    }
}

template <typename T>
void Queue<T>::deserialize(BinaryReader& reader) {
    const auto count = reader.readU64();
    if (count > 100'000'000ULL) {
        throw SerializationError("Queue: element count is too large");
    }
    Queue restored;
    for (std::uint64_t i = 0; i < count; ++i) {
        restored.push(readValue<T>(reader));
    }
    *this = std::move(restored);
}

template <typename T>
void Queue<T>::serializeText(std::ostream& out) const {
    const auto values = data_.toVector();
    out << values.size() << ' ';
    for (const auto& value : values) {
        writeTextValue(out, value);
        out << ' ';
    }
}

template <typename T>
void Queue<T>::deserializeText(std::istream& in) {
    std::size_t count = 0;
    in >> count;
    if (!in || count > 100'000'000ULL) {
        throw SerializationError("Queue: invalid text element count");
    }
    Queue restored;
    for (std::size_t i = 0; i < count; ++i) {
        restored.push(readTextValue<T>(in));
    }
    *this = std::move(restored);
}

}  // namespace lr3
