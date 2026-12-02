#include "serialization.hpp"

#include <array>
#include <cstring>
#include <istream>
#include <limits>
#include <ostream>

namespace lr3 {
namespace {

void writeBigEndian(std::ostream& out, std::uint64_t value, std::size_t bytes) {
    std::array<char, 8> buffer{};
    for (std::size_t i = 0; i < bytes; ++i) {
        buffer[bytes - 1U - i] = static_cast<char>(value & 0xFFU);
        value >>= 8U;
    }
    out.write(buffer.data(), static_cast<std::streamsize>(bytes));
}

std::uint64_t readBigEndian(std::istream& in, std::size_t bytes) {
    std::uint64_t value = 0;
    for (std::size_t i = 0; i < bytes; ++i) {
        const int byte = in.get();
        if (byte == std::char_traits<char>::eof()) {
            throw SerializationError("unexpected end of binary input");
        }
        value = (value << 8U) | static_cast<unsigned char>(byte);
    }
    return value;
}

}  // namespace

BinaryWriter::BinaryWriter(std::ostream& out) : out_(out) {}

void BinaryWriter::writeU8(std::uint8_t value) {
    writeBigEndian(out_, value, 1);
    ++written_;
}

void BinaryWriter::writeU32(std::uint32_t value) {
    writeBigEndian(out_, value, 4);
    written_ += 4;
}

void BinaryWriter::writeU64(std::uint64_t value) {
    writeBigEndian(out_, value, 8);
    written_ += 8;
}

void BinaryWriter::writeI64(std::int64_t value) {
    writeU64(static_cast<std::uint64_t>(value));
}

void BinaryWriter::writeDouble(double value) {
    static_assert(sizeof(double) == sizeof(std::uint64_t));
    std::uint64_t bits = 0;
    std::memcpy(&bits, &value, sizeof(bits));
    writeU64(bits);
}

void BinaryWriter::writeBool(bool value) {
    writeU8(value ? 1U : 0U);
}

void BinaryWriter::writeString(std::string_view value) {
    if (value.size() > std::numeric_limits<std::uint32_t>::max()) {
        throw SerializationError("string is too long for binary format");
    }
    writeU32(static_cast<std::uint32_t>(value.size()));
    writeRaw(value.data(), value.size());
}

void BinaryWriter::writeRaw(const void* data, std::size_t size) {
    if (size > 0) {
        out_.write(static_cast<const char*>(data), static_cast<std::streamsize>(size));
        if (!out_) {
            throw SerializationError("failed to write binary data");
        }
    }
    written_ += size;
}

BinaryReader::BinaryReader(std::istream& in) : in_(in) {}

std::uint8_t BinaryReader::readU8() {
    const auto value = static_cast<std::uint8_t>(readBigEndian(in_, 1));
    ++read_;
    return value;
}

std::uint32_t BinaryReader::readU32() {
    const auto value = static_cast<std::uint32_t>(readBigEndian(in_, 4));
    read_ += 4;
    return value;
}

std::uint64_t BinaryReader::readU64() {
    const auto value = readBigEndian(in_, 8);
    read_ += 8;
    return value;
}

std::int64_t BinaryReader::readI64() {
    return static_cast<std::int64_t>(readU64());
}

double BinaryReader::readDouble() {
    const std::uint64_t bits = readU64();
    double value = 0.0;
    std::memcpy(&value, &bits, sizeof(value));
    return value;
}

bool BinaryReader::readBool() {
    const std::uint8_t value = readU8();
    if (value > 1U) {
        throw SerializationError("invalid boolean value");
    }
    return value == 1U;
}

std::string BinaryReader::readString(std::size_t maxLength) {
    const std::uint32_t length = readU32();
    if (length > maxLength) {
        throw SerializationError("string length exceeds limit");
    }
    std::string value(length, '\0');
    readRaw(value.data(), length);
    return value;
}

void BinaryReader::readRaw(void* data, std::size_t size) {
    if (size > 0) {
        in_.read(static_cast<char*>(data), static_cast<std::streamsize>(size));
        if (static_cast<std::size_t>(in_.gcount()) != size) {
            throw SerializationError("unexpected end of binary input");
        }
    }
    read_ += size;
}

void BinaryReader::skip(std::size_t size) {
    in_.ignore(static_cast<std::streamsize>(size));
    if (static_cast<std::size_t>(in_.gcount()) != size) {
        throw SerializationError("unexpected end of binary input while skipping");
    }
    read_ += size;
}

bool BinaryReader::eof() const {
    return in_.peek() == std::char_traits<char>::eof();
}

void writeMagic(BinaryWriter& writer, std::string_view magic) {
    writer.writeRaw(magic.data(), magic.size());
}

void readMagic(BinaryReader& reader, std::string_view expected) {
    std::string actual(expected.size(), '\0');
    reader.readRaw(actual.data(), actual.size());
    if (actual != expected) {
        throw SerializationError("invalid file magic");
    }
}

}  // namespace lr3
