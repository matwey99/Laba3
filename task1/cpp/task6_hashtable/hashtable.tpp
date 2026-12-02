#pragma once

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <utility>

namespace lr3 {

template <typename V>
ChainedHashTable<V>::ChainedHashTable(std::size_t initialBuckets, double maxLoadFactor)
    : buckets_(initialBuckets == 0 ? 1 : initialBuckets), maxLoadFactor_(maxLoadFactor) {
    if (!(maxLoadFactor_ > 0.0) || maxLoadFactor_ > 1.0) {
        throw std::invalid_argument("ChainedHashTable: maxLoadFactor must be in (0, 1]");
    }
}

template <typename V>
std::size_t ChainedHashTable<V>::bucketIndex(const std::string& key) const {
    return hashDivision(key, buckets_.size());
}

template <typename V>
HashEntry<V>* ChainedHashTable<V>::findEntry(const std::string& key) {
    auto& bucket = buckets_[bucketIndex(key)];
    const auto iterator =
        std::find_if(bucket.begin(), bucket.end(),
                     [&key](const HashEntry<V>& entry) { return entry.key == key; });
    return iterator == bucket.end() ? nullptr : &*iterator;
}

template <typename V>
const HashEntry<V>* ChainedHashTable<V>::findEntry(const std::string& key) const {
    const auto& bucket = buckets_[bucketIndex(key)];
    const auto iterator =
        std::find_if(bucket.begin(), bucket.end(),
                     [&key](const HashEntry<V>& entry) { return entry.key == key; });
    return iterator == bucket.end() ? nullptr : &*iterator;
}

template <typename V>
bool ChainedHashTable<V>::insert(const std::string& key, const V& value) {
    if (findEntry(key) != nullptr) {
        return false;
    }
    if (static_cast<double>(count_ + 1) > static_cast<double>(buckets_.size()) * maxLoadFactor_) {
        rehash(buckets_.size() * 2);
    }
    buckets_[bucketIndex(key)].push_back(HashEntry<V>{key, value});
    ++count_;
    return true;
}

template <typename V>
void ChainedHashTable<V>::set(const std::string& key, const V& value) {
    if (HashEntry<V>* entry = findEntry(key); entry != nullptr) {
        entry->value = value;
        return;
    }
    insert(key, value);
}

template <typename V>
bool ChainedHashTable<V>::get(const std::string& key, V& result) const {
    const HashEntry<V>* entry = findEntry(key);
    if (entry == nullptr) {
        return false;
    }
    result = entry->value;
    return true;
}

template <typename V>
const V* ChainedHashTable<V>::getPtr(const std::string& key) const {
    const HashEntry<V>* entry = findEntry(key);
    return entry == nullptr ? nullptr : &entry->value;
}

template <typename V>
V* ChainedHashTable<V>::getPtr(const std::string& key) {
    HashEntry<V>* entry = findEntry(key);
    return entry == nullptr ? nullptr : &entry->value;
}

template <typename V>
bool ChainedHashTable<V>::remove(const std::string& key) {
    auto& bucket = buckets_[bucketIndex(key)];
    const auto iterator =
        std::find_if(bucket.begin(), bucket.end(),
                     [&key](const HashEntry<V>& entry) { return entry.key == key; });
    if (iterator == bucket.end()) {
        return false;
    }
    bucket.erase(iterator);
    --count_;
    return true;
}

template <typename V>
bool ChainedHashTable<V>::contains(const std::string& key) const {
    return findEntry(key) != nullptr;
}

template <typename V>
double ChainedHashTable<V>::loadFactor() const noexcept {
    return buckets_.empty() ? 0.0
                            : static_cast<double>(count_) / static_cast<double>(buckets_.size());
}

template <typename V>
void ChainedHashTable<V>::clear() noexcept {
    for (auto& bucket : buckets_) {
        bucket.clear();
    }
    count_ = 0;
}

template <typename V>
void ChainedHashTable<V>::rehash(std::size_t newBucketCount) {
    if (newBucketCount < 1) {
        newBucketCount = 1;
    }
    std::vector<HashEntry<V>> items;
    items.reserve(count_);
    for (const auto& bucket : buckets_) {
        for (const auto& entry : bucket) {
            items.push_back(entry);
        }
    }
    buckets_.clear();
    buckets_.resize(newBucketCount);
    count_ = 0;
    for (const auto& entry : items) {
        set(entry.key, entry.value);
    }
}

template <typename V>
void ChainedHashTable<V>::print(std::ostream& out) const {
    out << '{';
    bool first = true;
    for (const auto& bucket : buckets_) {
        for (const auto& entry : bucket) {
            if (!first) {
                out << ", ";
            }
            out << entry;
            first = false;
        }
    }
    out << '}';
}

template <typename V>
void ChainedHashTable<V>::serialize(BinaryWriter& writer) const {
    writer.writeU64(static_cast<std::uint64_t>(buckets_.size()));
    writer.writeDouble(maxLoadFactor_);
    writer.writeU64(static_cast<std::uint64_t>(count_));
    for (const auto& bucket : buckets_) {
        for (const auto& entry : bucket) {
            writer.writeString(entry.key);
            writeValue(writer, entry.value);
        }
    }
}

template <typename V>
void ChainedHashTable<V>::deserialize(BinaryReader& reader) {
    const auto bucketCount = reader.readU64();
    const double maxLoadFactor = reader.readDouble();
    const auto count = reader.readU64();
    if (bucketCount == 0 || bucketCount > 10'000'000ULL || count > 100'000'000ULL) {
        throw SerializationError("ChainedHashTable: invalid table size");
    }
    ChainedHashTable restored(static_cast<std::size_t>(bucketCount), maxLoadFactor);
    for (std::uint64_t i = 0; i < count; ++i) {
        const std::string key = reader.readString();
        const V value = readValue<V>(reader);
        restored.set(key, value);
    }
    *this = std::move(restored);
}

template <typename V>
void ChainedHashTable<V>::serializeText(std::ostream& out) const {
    out << buckets_.size() << ' ' << maxLoadFactor_ << ' ' << count_ << ' ';
    for (const auto& bucket : buckets_) {
        for (const auto& entry : bucket) {
            writeTextValue(out, entry.key);
            out << ' ';
            writeTextValue(out, entry.value);
            out << ' ';
        }
    }
}

template <typename V>
void ChainedHashTable<V>::deserializeText(std::istream& in) {
    std::size_t bucketCount = 0;
    double maxLoadFactor = 0.0;
    std::size_t count = 0;
    in >> bucketCount >> maxLoadFactor >> count;
    if (!in || bucketCount == 0 || bucketCount > 10'000'000ULL || count > 100'000'000ULL) {
        throw SerializationError("ChainedHashTable: invalid text table size");
    }
    ChainedHashTable restored(bucketCount, maxLoadFactor);
    for (std::size_t i = 0; i < count; ++i) {
        const std::string key = readTextValue<std::string>(in);
        const V value = readTextValue<V>(in);
        restored.set(key, value);
    }
    *this = std::move(restored);
}

template <typename V>
CuckooHashTable<V>::CuckooHashTable(std::size_t initialCapacity, double maxLoadFactor)
    : table1_(initialCapacity == 0 ? 1 : initialCapacity),
      table2_(initialCapacity == 0 ? 1 : initialCapacity),
      maxLoadFactor_(maxLoadFactor) {
    if (!(maxLoadFactor_ > 0.0) || maxLoadFactor_ >= 1.0) {
        throw std::invalid_argument("CuckooHashTable: maxLoadFactor must be in (0, 1)");
    }
}

template <typename V>
HashEntry<V>* CuckooHashTable<V>::findEntry(const std::string& key) {
    const std::size_t capacity = table1_.size();
    const std::size_t i1 = hashDivision(key, capacity);
    if (table1_[i1].has_value() && table1_[i1]->key == key) {
        return &*table1_[i1];
    }
    const std::size_t i2 = hashMultiplication(key, capacity);
    if (table2_[i2].has_value() && table2_[i2]->key == key) {
        return &*table2_[i2];
    }
    return nullptr;
}

template <typename V>
const HashEntry<V>* CuckooHashTable<V>::findEntry(const std::string& key) const {
    const std::size_t capacity = table1_.size();
    const std::size_t i1 = hashDivision(key, capacity);
    if (table1_[i1].has_value() && table1_[i1]->key == key) {
        return &*table1_[i1];
    }
    const std::size_t i2 = hashMultiplication(key, capacity);
    if (table2_[i2].has_value() && table2_[i2]->key == key) {
        return &*table2_[i2];
    }
    return nullptr;
}

template <typename V>
bool CuckooHashTable<V>::place(HashEntry<V> entry) {
    const std::size_t capacity = table1_.size();
    std::size_t side = 0;
    for (std::size_t step = 0; step < 2 * capacity + 1; ++step) {
        auto& table = side == 0 ? table1_ : table2_;
        const std::size_t index =
            side == 0 ? hashDivision(entry.key, capacity) : hashMultiplication(entry.key, capacity);
        if (!table[index].has_value()) {
            table[index] = std::move(entry);
            return true;
        }
        std::swap(*table[index], entry);
        side ^= 1U;
    }
    return false;
}

template <typename V>
std::vector<HashEntry<V>> CuckooHashTable<V>::entries() const {
    std::vector<HashEntry<V>> result;
    result.reserve(count_);
    for (const auto& slot : table1_) {
        if (slot.has_value()) {
            result.push_back(*slot);
        }
    }
    for (const auto& slot : table2_) {
        if (slot.has_value()) {
            result.push_back(*slot);
        }
    }
    return result;
}

template <typename V>
void CuckooHashTable<V>::rebuild(std::size_t newCapacity,
                                 const std::optional<HashEntry<V>>& pending) {
    std::vector<HashEntry<V>> items = entries();
    if (pending.has_value()) {
        items.push_back(*pending);
    }
    const std::vector<HashEntry<V>> original = items;
    std::size_t capacity = std::max<std::size_t>(2, newCapacity);
    for (;;) {
        table1_.assign(capacity, std::nullopt);
        table2_.assign(capacity, std::nullopt);
        count_ = 0;
        items = original;
        bool ok = true;
        for (auto& item : items) {
            if (!place(item)) {
                ok = false;
                break;
            }
            ++count_;
        }
        if (ok) {
            return;
        }
        capacity *= 2;
    }
}

template <typename V>
bool CuckooHashTable<V>::insert(const std::string& key, const V& value) {
    if (contains(key)) {
        return false;
    }
    set(key, value);
    return true;
}

template <typename V>
void CuckooHashTable<V>::set(const std::string& key, const V& value) {
    if (HashEntry<V>* existing = findEntry(key); existing != nullptr) {
        existing->value = value;
        return;
    }
    if (static_cast<double>(count_ + 1) > static_cast<double>(table1_.size()) * maxLoadFactor_) {
        rebuild(table1_.size() * 2);
    }
    HashEntry<V> entry{key, value};
    if (!place(entry)) {
        rebuild(table1_.size() * 2, entry);
        return;
    }
    ++count_;
}

template <typename V>
bool CuckooHashTable<V>::get(const std::string& key, V& result) const {
    const HashEntry<V>* entry = findEntry(key);
    if (entry == nullptr) {
        return false;
    }
    result = entry->value;
    return true;
}

template <typename V>
const V* CuckooHashTable<V>::getPtr(const std::string& key) const {
    const HashEntry<V>* entry = findEntry(key);
    return entry == nullptr ? nullptr : &entry->value;
}

template <typename V>
V* CuckooHashTable<V>::getPtr(const std::string& key) {
    HashEntry<V>* entry = findEntry(key);
    return entry == nullptr ? nullptr : &entry->value;
}

template <typename V>
bool CuckooHashTable<V>::remove(const std::string& key) {
    const std::size_t capacity = table1_.size();
    const std::size_t i1 = hashDivision(key, capacity);
    if (table1_[i1].has_value() && table1_[i1]->key == key) {
        table1_[i1].reset();
        --count_;
        return true;
    }
    const std::size_t i2 = hashMultiplication(key, capacity);
    if (table2_[i2].has_value() && table2_[i2]->key == key) {
        table2_[i2].reset();
        --count_;
        return true;
    }
    return false;
}

template <typename V>
bool CuckooHashTable<V>::contains(const std::string& key) const {
    return findEntry(key) != nullptr;
}

template <typename V>
double CuckooHashTable<V>::loadFactor() const noexcept {
    return table1_.empty() ? 0.0
                           : static_cast<double>(count_) / static_cast<double>(table1_.size());
}

template <typename V>
void CuckooHashTable<V>::clear() noexcept {
    for (auto& slot : table1_) {
        slot.reset();
    }
    for (auto& slot : table2_) {
        slot.reset();
    }
    count_ = 0;
}

template <typename V>
void CuckooHashTable<V>::print(std::ostream& out) const {
    out << '{';
    bool first = true;
    for (const auto& entry : entries()) {
        if (!first) {
            out << ", ";
        }
        out << entry;
        first = false;
    }
    out << '}';
}

template <typename V>
void CuckooHashTable<V>::serialize(BinaryWriter& writer) const {
    writer.writeU64(static_cast<std::uint64_t>(table1_.size()));
    writer.writeDouble(maxLoadFactor_);
    writer.writeU64(static_cast<std::uint64_t>(count_));
    for (const auto& entry : entries()) {
        writer.writeString(entry.key);
        writeValue(writer, entry.value);
    }
}

template <typename V>
void CuckooHashTable<V>::deserialize(BinaryReader& reader) {
    const auto capacity = reader.readU64();
    const double maxLoadFactor = reader.readDouble();
    const auto count = reader.readU64();
    if (capacity == 0 || capacity > 10'000'000ULL || count > 100'000'000ULL) {
        throw SerializationError("CuckooHashTable: invalid table size");
    }
    CuckooHashTable restored(static_cast<std::size_t>(capacity), maxLoadFactor);
    for (std::uint64_t i = 0; i < count; ++i) {
        const std::string key = reader.readString();
        const V value = readValue<V>(reader);
        restored.set(key, value);
    }
    *this = std::move(restored);
}

template <typename V>
void CuckooHashTable<V>::serializeText(std::ostream& out) const {
    out << table1_.size() << ' ' << maxLoadFactor_ << ' ' << count_ << ' ';
    for (const auto& entry : entries()) {
        writeTextValue(out, entry.key);
        out << ' ';
        writeTextValue(out, entry.value);
        out << ' ';
    }
}

template <typename V>
void CuckooHashTable<V>::deserializeText(std::istream& in) {
    std::size_t capacity = 0;
    double maxLoadFactor = 0.0;
    std::size_t count = 0;
    in >> capacity >> maxLoadFactor >> count;
    if (!in || capacity == 0 || capacity > 10'000'000ULL || count > 100'000'000ULL) {
        throw SerializationError("CuckooHashTable: invalid text table size");
    }
    CuckooHashTable restored(capacity, maxLoadFactor);
    for (std::size_t i = 0; i < count; ++i) {
        const std::string key = readTextValue<std::string>(in);
        const V value = readTextValue<V>(in);
        restored.set(key, value);
    }
    *this = std::move(restored);
}

}  // namespace lr3
