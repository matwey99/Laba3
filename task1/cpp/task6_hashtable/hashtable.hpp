#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <ostream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "container.hpp"
#include "serialization.hpp"

namespace lr3 {

// Полиномиальный хеш строки.
[[nodiscard]] std::uint64_t keyToInt(std::string_view key);
// Метод деления.
[[nodiscard]] std::size_t hashDivision(std::string_view key, std::size_t buckets);
// Метод умножения Кнута.
[[nodiscard]] std::size_t hashMultiplication(std::string_view key, std::size_t buckets);

template <typename V>
struct HashEntry {
    std::string key;
    V value;
};

template <typename V>
std::ostream& operator<<(std::ostream& out, const HashEntry<V>& entry) {
    out << entry.key << ": " << entry.value;
    return out;
}

// Таблица с цепочками.
template <typename V>
class ChainedHashTable final : public Container, public Serializable, public TextSerializable {
   public:
    explicit ChainedHashTable(std::size_t initialBuckets = 16, double maxLoadFactor = 1.0);

    bool insert(const std::string& key, const V& value);
    void set(const std::string& key, const V& value);
    [[nodiscard]] bool get(const std::string& key, V& result) const;
    [[nodiscard]] const V* getPtr(const std::string& key) const;
    [[nodiscard]] V* getPtr(const std::string& key);
    bool remove(const std::string& key);
    [[nodiscard]] bool contains(const std::string& key) const;

    [[nodiscard]] std::size_t size() const noexcept override { return count_; }
    [[nodiscard]] bool empty() const noexcept override { return count_ == 0; }
    [[nodiscard]] std::size_t bucketCount() const noexcept { return buckets_.size(); }
    [[nodiscard]] double loadFactor() const noexcept;
    void clear() noexcept override;

    [[nodiscard]] std::string typeName() const override { return "ChainedHashTable"; }
    void print(std::ostream& out) const override;
    void serialize(BinaryWriter& writer) const override;
    void deserialize(BinaryReader& reader) override;
    void serializeText(std::ostream& out) const override;
    void deserializeText(std::istream& in) override;

   private:
    std::vector<std::vector<HashEntry<V>>> buckets_;
    std::size_t count_ = 0;
    double maxLoadFactor_ = 1.0;

    [[nodiscard]] std::size_t bucketIndex(const std::string& key) const;
    [[nodiscard]] HashEntry<V>* findEntry(const std::string& key);
    [[nodiscard]] const HashEntry<V>* findEntry(const std::string& key) const;
    void rehash(std::size_t newBucketCount);
};

// Таблица с кукушкиным хешированием.
template <typename V>
class CuckooHashTable final : public Container, public Serializable, public TextSerializable {
   public:
    explicit CuckooHashTable(std::size_t initialCapacity = 16, double maxLoadFactor = 0.5);

    bool insert(const std::string& key, const V& value);
    void set(const std::string& key, const V& value);
    [[nodiscard]] bool get(const std::string& key, V& result) const;
    [[nodiscard]] const V* getPtr(const std::string& key) const;
    [[nodiscard]] V* getPtr(const std::string& key);
    bool remove(const std::string& key);
    [[nodiscard]] bool contains(const std::string& key) const;

    [[nodiscard]] std::size_t size() const noexcept override { return count_; }
    [[nodiscard]] bool empty() const noexcept override { return count_ == 0; }
    [[nodiscard]] std::size_t bucketCount() const noexcept { return table1_.size(); }
    [[nodiscard]] double loadFactor() const noexcept;
    void clear() noexcept override;

    [[nodiscard]] std::string typeName() const override { return "CuckooHashTable"; }
    void print(std::ostream& out) const override;
    void serialize(BinaryWriter& writer) const override;
    void deserialize(BinaryReader& reader) override;
    void serializeText(std::ostream& out) const override;
    void deserializeText(std::istream& in) override;

   private:
    std::vector<std::optional<HashEntry<V>>> table1_;
    std::vector<std::optional<HashEntry<V>>> table2_;
    std::size_t count_ = 0;
    double maxLoadFactor_ = 0.5;

    [[nodiscard]] HashEntry<V>* findEntry(const std::string& key);
    [[nodiscard]] const HashEntry<V>* findEntry(const std::string& key) const;
    bool place(HashEntry<V> entry);
    void rebuild(std::size_t newCapacity,
                 const std::optional<HashEntry<V>>& pending = std::nullopt);
    [[nodiscard]] std::vector<HashEntry<V>> entries() const;
};

}  // namespace lr3

#include "hashtable.tpp"
