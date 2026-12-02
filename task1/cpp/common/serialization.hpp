#pragma once

#include <cstdint>
#include <iomanip>
#include <iosfwd>
#include <istream>
#include <ostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>

namespace lr3 {

class SerializationError : public std::runtime_error {
   public:
    explicit SerializationError(const std::string& message) : std::runtime_error(message) {}
};

// Бинарный писатель (big-endian).
class BinaryWriter {
   public:
    explicit BinaryWriter(std::ostream& out);

    void writeU8(std::uint8_t value);
    void writeU32(std::uint32_t value);
    void writeU64(std::uint64_t value);
    void writeI64(std::int64_t value);
    void writeDouble(double value);
    void writeBool(bool value);
    void writeString(std::string_view value);
    void writeRaw(const void* data, std::size_t size);

    [[nodiscard]] std::size_t bytesWritten() const noexcept { return written_; }

   private:
    std::ostream& out_;
    std::size_t written_ = 0;
};

// Бинарный читатель.
class BinaryReader {
   public:
    explicit BinaryReader(std::istream& in);

    [[nodiscard]] std::uint8_t readU8();
    [[nodiscard]] std::uint32_t readU32();
    [[nodiscard]] std::uint64_t readU64();
    [[nodiscard]] std::int64_t readI64();
    [[nodiscard]] double readDouble();
    [[nodiscard]] bool readBool();
    [[nodiscard]] std::string readString(std::size_t maxLength = 64U * 1024U * 1024U);
    void readRaw(void* data, std::size_t size);
    void skip(std::size_t size);

    [[nodiscard]] std::size_t bytesRead() const noexcept { return read_; }
    [[nodiscard]] bool eof() const;

   private:
    std::istream& in_;
    std::size_t read_ = 0;
};

// Интерфейс бинарной сериализации.
class Serializable {
   public:
    Serializable() = default;
    Serializable(const Serializable&) = default;
    Serializable(Serializable&&) noexcept = default;
    Serializable& operator=(const Serializable&) = default;
    Serializable& operator=(Serializable&&) noexcept = default;
    virtual ~Serializable() = default;

    virtual void serialize(BinaryWriter& writer) const = 0;
    virtual void deserialize(BinaryReader& reader) = 0;
};

// Интерфейс текстовой сериализации.
class TextSerializable {
   public:
    TextSerializable() = default;
    TextSerializable(const TextSerializable&) = default;
    TextSerializable(TextSerializable&&) noexcept = default;
    TextSerializable& operator=(const TextSerializable&) = default;
    TextSerializable& operator=(TextSerializable&&) noexcept = default;
    virtual ~TextSerializable() = default;

    virtual void serializeText(std::ostream& out) const = 0;
    virtual void deserializeText(std::istream& in) = 0;
};

void writeMagic(BinaryWriter& writer, std::string_view magic);
void readMagic(BinaryReader& reader, std::string_view expected);

template <typename T>
struct AlwaysFalse : std::false_type {};

template <typename T>
void writeTextValue(std::ostream& out, const T& value) {
    if constexpr (std::is_same_v<T, std::string>) {
        out << std::quoted(value);
    } else if constexpr (std::is_same_v<T, bool>) {
        out << (value ? 1 : 0);
    } else if constexpr (std::is_arithmetic_v<T>) {
        out << value;
    } else {
        static_assert(AlwaysFalse<T>::value, "writeTextValue: unsupported value type");
    }
}

template <typename T>
T readTextValue(std::istream& in) {
    T value{};
    if constexpr (std::is_same_v<T, std::string>) {
        in >> std::quoted(value);
    } else if constexpr (std::is_same_v<T, bool>) {
        int raw = 0;
        in >> raw;
        value = (raw != 0);
    } else if constexpr (std::is_arithmetic_v<T>) {
        in >> value;
    } else {
        static_assert(AlwaysFalse<T>::value, "readTextValue: unsupported value type");
    }
    if (!in) {
        throw SerializationError("failed to read a text value");
    }
    return value;
}

template <typename T>
void writeValue(BinaryWriter& writer, const T& value) {
    if constexpr (std::is_same_v<T, std::string>) {
        writer.writeString(value);
    } else if constexpr (std::is_same_v<T, bool>) {
        writer.writeBool(value);
    } else if constexpr (std::is_integral_v<T>) {
        if constexpr (std::is_signed_v<T>) {
            writer.writeI64(static_cast<std::int64_t>(value));
        } else {
            writer.writeU64(static_cast<std::uint64_t>(value));
        }
    } else if constexpr (std::is_floating_point_v<T>) {
        writer.writeDouble(static_cast<double>(value));
    } else {
        static_assert(AlwaysFalse<T>::value, "writeValue: unsupported value type");
    }
}

template <typename T>
T readValue(BinaryReader& reader) {
    if constexpr (std::is_same_v<T, std::string>) {
        return reader.readString();
    } else if constexpr (std::is_same_v<T, bool>) {
        return reader.readBool();
    } else if constexpr (std::is_integral_v<T>) {
        if constexpr (std::is_signed_v<T>) {
            return static_cast<T>(reader.readI64());
        } else {
            return static_cast<T>(reader.readU64());
        }
    } else if constexpr (std::is_floating_point_v<T>) {
        return static_cast<T>(reader.readDouble());
    } else {
        static_assert(AlwaysFalse<T>::value, "readValue: unsupported value type");
    }
}

}  // namespace lr3
