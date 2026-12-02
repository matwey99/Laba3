#pragma once

#include <stdexcept>
#include <utility>

namespace lr3 {

template <typename T>
T Stack<T>::pop() {
    T result{};
    if (!tryPop(result)) {
        throw std::underflow_error("Stack::pop: stack is empty");
    }
    return result;
}

template <typename T>
bool Stack<T>::tryPop(T& result) {
    auto value = data_.popFront();
    if (!value.has_value()) {
        return false;
    }
    result = std::move(*value);
    return true;
}

template <typename T>
T& Stack<T>::top() {
    return data_.front();
}

template <typename T>
const T& Stack<T>::top() const {
    return data_.front();
}

template <typename T>
void Stack<T>::print(std::ostream& out) const {
    out << "top -> ";
    data_.print(out);
}

template <typename T>
void Stack<T>::serialize(BinaryWriter& writer) const {
    const auto values = data_.toVector();
    writer.writeU64(static_cast<std::uint64_t>(values.size()));
    for (std::size_t i = values.size(); i > 0; --i) {
        writeValue(writer, values[i - 1]);
    }
}

template <typename T>
void Stack<T>::deserialize(BinaryReader& reader) {
    const auto count = reader.readU64();
    if (count > 100'000'000ULL) {
        throw SerializationError("Stack: element count is too large");
    }
    Stack restored;
    for (std::uint64_t i = 0; i < count; ++i) {
        restored.push(readValue<T>(reader));
    }
    *this = std::move(restored);
}

template <typename T>
void Stack<T>::serializeText(std::ostream& out) const {
    const auto values = data_.toVector();
    out << values.size() << ' ';
    for (std::size_t i = values.size(); i > 0; --i) {
        writeTextValue(out, values[i - 1]);
        out << ' ';
    }
}

template <typename T>
void Stack<T>::deserializeText(std::istream& in) {
    std::size_t count = 0;
    in >> count;
    if (!in || count > 100'000'000ULL) {
        throw SerializationError("Stack: invalid text element count");
    }
    Stack restored;
    for (std::size_t i = 0; i < count; ++i) {
        restored.push(readTextValue<T>(in));
    }
    *this = std::move(restored);
}

}  // namespace lr3
