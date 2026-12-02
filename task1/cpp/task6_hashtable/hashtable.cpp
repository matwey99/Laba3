#include "hashtable.hpp"

namespace lr3 {
namespace {

// Старшие 64 бита произведения.
std::uint64_t multiplyHigh(std::uint64_t lhs, std::uint64_t rhs) {
    const std::uint64_t lhsLow = lhs & 0xFFFFFFFFULL;
    const std::uint64_t lhsHigh = lhs >> 32U;
    const std::uint64_t rhsLow = rhs & 0xFFFFFFFFULL;
    const std::uint64_t rhsHigh = rhs >> 32U;

    const std::uint64_t lowLow = lhsLow * rhsLow;
    const std::uint64_t lowHigh = lhsLow * rhsHigh;
    const std::uint64_t highLow = lhsHigh * rhsLow;
    const std::uint64_t highHigh = lhsHigh * rhsHigh;

    const std::uint64_t middle =
        (lowLow >> 32U) + (lowHigh & 0xFFFFFFFFULL) + (highLow & 0xFFFFFFFFULL);
    return highHigh + (lowHigh >> 32U) + (highLow >> 32U) + (middle >> 32U);
}

}  // namespace

std::uint64_t keyToInt(std::string_view key) {
    std::uint64_t hash = 0;
    for (const unsigned char byte : key) {
        hash = hash * 131ULL + static_cast<std::uint64_t>(byte);
    }
    return hash;
}

std::size_t hashDivision(std::string_view key, std::size_t buckets) {
    if (buckets == 0) {
        throw std::invalid_argument("hashDivision: bucket count must be positive");
    }
    return static_cast<std::size_t>(keyToInt(key) % static_cast<std::uint64_t>(buckets));
}

std::size_t hashMultiplication(std::string_view key, std::size_t buckets) {
    if (buckets == 0) {
        throw std::invalid_argument("hashMultiplication: bucket count must be positive");
    }
    constexpr std::uint64_t knuthA = 0x9E3779B97F4A7C15ULL;
    const std::uint64_t product = keyToInt(key) * knuthA;
    const std::uint64_t high = multiplyHigh(product, static_cast<std::uint64_t>(buckets));
    return static_cast<std::size_t>(high);
}

}  // namespace lr3
