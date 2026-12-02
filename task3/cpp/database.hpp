#pragma once

#include <cstddef>
#include <filesystem>
#include <iosfwd>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "container.hpp"

namespace lr3 {

class CommandError : public std::runtime_error {
   public:
    explicit CommandError(const std::string& message) : std::runtime_error(message) {}
};

// Формат файла.
enum class Format { Auto, Binary, Text };

// Файловая база контейнеров.
class Database {
   public:
    Database() = default;
    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;
    Database(Database&&) noexcept = default;
    Database& operator=(Database&&) noexcept = default;
    ~Database() = default;

    void load(const std::filesystem::path& path, Format format = Format::Auto);
    void save(const std::filesystem::path& path, Format format = Format::Auto) const;
    [[nodiscard]] std::string execute(const std::string& query);
    void clear() noexcept;
    [[nodiscard]] bool changed() const noexcept { return changed_; }
    [[nodiscard]] std::size_t recordCount() const noexcept { return records_.size(); }
    [[nodiscard]] std::vector<std::string> names() const;

   private:
    struct Record {
        char type = 'M';
        std::string name;
        std::unique_ptr<Container> container;
    };

    std::map<std::string, Record> records_;
    bool changed_ = false;

    [[nodiscard]] static std::unique_ptr<Container> makeContainer(char type);
    [[nodiscard]] static Format resolveFormat(const std::filesystem::path& path, Format format);
    void loadBinary(std::istream& input);
    void loadText(std::istream& input);
    void saveBinary(std::ostream& output) const;
    void saveText(std::ostream& output) const;
    [[nodiscard]] Record* findRecord(const std::string& name);
    [[nodiscard]] const Record* findRecord(const std::string& name) const;
    [[nodiscard]] Container& getOrCreate(const std::string& name, char type);
    [[nodiscard]] Container& getExisting(const std::string& name, char type);
    [[nodiscard]] Record& getRecord(const std::string& name);
    [[nodiscard]] const Record& getRecord(const std::string& name) const;
    [[nodiscard]] static std::size_t parseIndex(const std::string& token);
    [[nodiscard]] static std::string upper(std::string value);
};

}  // namespace lr3
