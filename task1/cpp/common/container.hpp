#pragma once

#include <cstddef>
#include <iosfwd>
#include <string>

namespace lr3 {

// Общий интерфейс контейнера.
class Container {
   public:
    Container() = default;
    Container(const Container&) = default;
    Container(Container&&) noexcept = default;
    Container& operator=(const Container&) = default;
    Container& operator=(Container&&) noexcept = default;
    virtual ~Container() = default;

    [[nodiscard]] virtual std::size_t size() const noexcept = 0;
    [[nodiscard]] virtual bool empty() const noexcept = 0;
    virtual void clear() noexcept = 0;
    [[nodiscard]] virtual std::string typeName() const = 0;
    virtual void print(std::ostream& out) const = 0;
};

inline std::ostream& operator<<(std::ostream& out, const Container& container) {
    container.print(out);
    return out;
}

}  // namespace lr3
