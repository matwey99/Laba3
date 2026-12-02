#pragma once

#include <cstddef>
#include <optional>
#include <ostream>
#include <vector>

#include "container.hpp"
#include "serialization.hpp"

namespace lr3 {

// Complete Binary Tree в level-order массиве.
template <typename T>
class CompleteBinaryTree final : public Container, public Serializable, public TextSerializable {
   public:
    CompleteBinaryTree() = default;

    void insert(const T& value);
    void insert(T&& value);
    void buildFromLevelOrder(const std::vector<std::optional<T>>& nodes);

    [[nodiscard]] bool search(const T& value) const;
    [[nodiscard]] bool get(std::size_t index, T& result) const;
    [[nodiscard]] std::optional<T> at(std::size_t index) const;
    [[nodiscard]] bool isComplete() const;
    [[nodiscard]] bool isFull() const;
    [[nodiscard]] std::size_t height() const;
    [[nodiscard]] std::size_t lastIndex() const;

    [[nodiscard]] const std::vector<std::optional<T>>& levelOrder() const { return nodes_; }
    [[nodiscard]] std::vector<T> inorder() const;
    [[nodiscard]] std::vector<T> preorder() const;
    [[nodiscard]] std::vector<T> postorder() const;
    [[nodiscard]] std::vector<T> bfs() const;

    [[nodiscard]] std::size_t size() const noexcept override { return size_; }
    [[nodiscard]] bool empty() const noexcept override { return size_ == 0; }
    void clear() noexcept override;

    [[nodiscard]] std::string typeName() const override { return "CompleteBinaryTree"; }
    void print(std::ostream& out) const override;
    void serialize(BinaryWriter& writer) const override;
    void deserialize(BinaryReader& reader) override;
    void serializeText(std::ostream& out) const override;
    void deserializeText(std::istream& in) override;

   private:
    std::vector<std::optional<T>> nodes_;
    std::size_t size_ = 0;

    void inorderAt(std::size_t index, std::vector<T>& out) const;
    void preorderAt(std::size_t index, std::vector<T>& out) const;
    void postorderAt(std::size_t index, std::vector<T>& out) const;
    [[nodiscard]] std::size_t heightAt(std::size_t index) const;
};

}  // namespace lr3

#include "tree.tpp"
