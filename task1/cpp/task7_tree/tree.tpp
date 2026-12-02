#pragma once

#include <algorithm>
#include <utility>

namespace lr3 {

template <typename T>
void CompleteBinaryTree<T>::insert(const T& value) {
    nodes_.emplace_back(value);
    ++size_;
}

template <typename T>
void CompleteBinaryTree<T>::insert(T&& value) {
    nodes_.emplace_back(std::move(value));
    ++size_;
}

template <typename T>
void CompleteBinaryTree<T>::buildFromLevelOrder(const std::vector<std::optional<T>>& nodes) {
    nodes_ = nodes;
    while (!nodes_.empty() && !nodes_.back().has_value()) {
        nodes_.pop_back();
    }
    size_ = static_cast<std::size_t>(std::count_if(
        nodes_.begin(), nodes_.end(), [](const auto& node) { return node.has_value(); }));
}

template <typename T>
bool CompleteBinaryTree<T>::search(const T& value) const {
    return std::any_of(nodes_.begin(), nodes_.end(),
                       [&value](const auto& node) { return node.has_value() && *node == value; });
}

template <typename T>
bool CompleteBinaryTree<T>::get(std::size_t index, T& result) const {
    if (index >= nodes_.size() || !nodes_[index].has_value()) {
        return false;
    }
    result = *nodes_[index];
    return true;
}

template <typename T>
std::optional<T> CompleteBinaryTree<T>::at(std::size_t index) const {
    if (index >= nodes_.size()) {
        return std::nullopt;
    }
    return nodes_[index];
}

template <typename T>
bool CompleteBinaryTree<T>::isComplete() const {
    const std::size_t last = lastIndex();
    if (last == 0 && size_ == 0) {
        return true;
    }
    for (std::size_t i = 0; i <= last && i < nodes_.size(); ++i) {
        if (!nodes_[i].has_value()) {
            return false;
        }
        if (i > 0) {
            const std::size_t parent = (i - 1) / 2;
            if (!nodes_[parent].has_value()) {
                return false;
            }
        }
    }
    return true;
}

template <typename T>
bool CompleteBinaryTree<T>::isFull() const {
    for (std::size_t i = 0; i < nodes_.size(); ++i) {
        const bool hasNode = nodes_[i].has_value();
        const std::size_t left = 2 * i + 1;
        const std::size_t right = 2 * i + 2;
        const bool hasLeft = left < nodes_.size() && nodes_[left].has_value();
        const bool hasRight = right < nodes_.size() && nodes_[right].has_value();
        if (!hasNode) {
            if (hasLeft || hasRight) {
                return false;
            }
            continue;
        }
        if (hasLeft != hasRight) {
            return false;
        }
    }
    return true;
}

template <typename T>
std::size_t CompleteBinaryTree<T>::height() const {
    return heightAt(0);
}

template <typename T>
std::size_t CompleteBinaryTree<T>::heightAt(std::size_t index) const {
    if (index >= nodes_.size() || !nodes_[index].has_value()) {
        return 0;
    }
    return 1 + std::max(heightAt(2 * index + 1), heightAt(2 * index + 2));
}

template <typename T>
std::size_t CompleteBinaryTree<T>::lastIndex() const {
    for (std::size_t i = nodes_.size(); i > 0; --i) {
        if (nodes_[i - 1].has_value()) {
            return i - 1;
        }
    }
    return 0;
}

template <typename T>
void CompleteBinaryTree<T>::inorderAt(std::size_t index, std::vector<T>& out) const {
    if (index >= nodes_.size() || !nodes_[index].has_value()) {
        return;
    }
    inorderAt(2 * index + 1, out);
    out.push_back(*nodes_[index]);
    inorderAt(2 * index + 2, out);
}

template <typename T>
void CompleteBinaryTree<T>::preorderAt(std::size_t index, std::vector<T>& out) const {
    if (index >= nodes_.size() || !nodes_[index].has_value()) {
        return;
    }
    out.push_back(*nodes_[index]);
    preorderAt(2 * index + 1, out);
    preorderAt(2 * index + 2, out);
}

template <typename T>
void CompleteBinaryTree<T>::postorderAt(std::size_t index, std::vector<T>& out) const {
    if (index >= nodes_.size() || !nodes_[index].has_value()) {
        return;
    }
    postorderAt(2 * index + 1, out);
    postorderAt(2 * index + 2, out);
    out.push_back(*nodes_[index]);
}

template <typename T>
std::vector<T> CompleteBinaryTree<T>::inorder() const {
    std::vector<T> result;
    result.reserve(size_);
    inorderAt(0, result);
    return result;
}

template <typename T>
std::vector<T> CompleteBinaryTree<T>::preorder() const {
    std::vector<T> result;
    result.reserve(size_);
    preorderAt(0, result);
    return result;
}

template <typename T>
std::vector<T> CompleteBinaryTree<T>::postorder() const {
    std::vector<T> result;
    result.reserve(size_);
    postorderAt(0, result);
    return result;
}

template <typename T>
std::vector<T> CompleteBinaryTree<T>::bfs() const {
    std::vector<T> result;
    result.reserve(size_);
    for (const auto& node : nodes_) {
        if (node.has_value()) {
            result.push_back(*node);
        }
    }
    return result;
}

template <typename T>
void CompleteBinaryTree<T>::clear() noexcept {
    nodes_.clear();
    size_ = 0;
}

template <typename T>
void CompleteBinaryTree<T>::print(std::ostream& out) const {
    out << '[';
    for (std::size_t i = 0; i < nodes_.size(); ++i) {
        if (i > 0) {
            out << ", ";
        }
        if (nodes_[i].has_value()) {
            out << *nodes_[i];
        } else {
            out << '#';
        }
    }
    out << ']';
}

template <typename T>
void CompleteBinaryTree<T>::serialize(BinaryWriter& writer) const {
    writer.writeU64(static_cast<std::uint64_t>(nodes_.size()));
    for (const auto& node : nodes_) {
        writer.writeBool(node.has_value());
        if (node.has_value()) {
            writeValue(writer, *node);
        }
    }
}

template <typename T>
void CompleteBinaryTree<T>::deserialize(BinaryReader& reader) {
    const auto count = reader.readU64();
    if (count > 100'000'000ULL) {
        throw SerializationError("CompleteBinaryTree: node count is too large");
    }
    std::vector<std::optional<T>> nodes;
    nodes.reserve(static_cast<std::size_t>(count));
    std::size_t values = 0;
    for (std::uint64_t i = 0; i < count; ++i) {
        if (reader.readBool()) {
            nodes.emplace_back(readValue<T>(reader));
            ++values;
        } else {
            nodes.emplace_back(std::nullopt);
        }
    }
    nodes_ = std::move(nodes);
    size_ = values;
}

template <typename T>
void CompleteBinaryTree<T>::serializeText(std::ostream& out) const {
    out << nodes_.size() << ' ';
    for (const auto& node : nodes_) {
        out << (node.has_value() ? 1 : 0) << ' ';
        if (node.has_value()) {
            writeTextValue(out, *node);
            out << ' ';
        }
    }
}

template <typename T>
void CompleteBinaryTree<T>::deserializeText(std::istream& in) {
    std::size_t count = 0;
    in >> count;
    if (!in || count > 100'000'000ULL) {
        throw SerializationError("CompleteBinaryTree: invalid text node count");
    }
    std::vector<std::optional<T>> nodes;
    nodes.reserve(count);
    std::size_t values = 0;
    for (std::size_t i = 0; i < count; ++i) {
        const bool present = readTextValue<bool>(in);
        if (present) {
            nodes.emplace_back(readTextValue<T>(in));
            ++values;
        } else {
            nodes.emplace_back(std::nullopt);
        }
    }
    nodes_ = std::move(nodes);
    size_ = values;
}

}  // namespace lr3
