#pragma once

#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace iguana::dom {

enum class NodeType { Document, Element, Text };

class Node {
public:
    explicit Node(NodeType type);
    virtual ~Node();

    Node(const Node&) = delete;
    Node& operator=(const Node&) = delete;
    Node(Node&&) = delete;
    Node& operator=(Node&&) = delete;

    [[nodiscard]] NodeType type() const noexcept;
    [[nodiscard]] Node* parent() noexcept;
    [[nodiscard]] const Node* parent() const noexcept;
    [[nodiscard]] const std::vector<std::unique_ptr<Node>>& children() const noexcept;
    [[nodiscard]] std::size_t child_count() const noexcept;

    bool append_child(std::unique_ptr<Node> child);
    [[nodiscard]] std::unique_ptr<Node> remove_child(std::size_t index);

protected:
    [[nodiscard]] virtual bool can_have_children() const noexcept;

private:
    [[nodiscard]] bool is_ancestor_of(const Node* candidate) const noexcept;
    NodeType type_;
    Node* parent_ { nullptr };
    std::vector<std::unique_ptr<Node>> children_;
};

class Document final : public Node {
public:
    Document();
};

class Element final : public Node {
public:
    explicit Element(std::string tag_name);
    [[nodiscard]] const std::string& tag_name() const noexcept;

    void set_attribute(std::string name, std::string value);
    [[nodiscard]] bool has_attribute(std::string_view name) const;
    [[nodiscard]] const std::string* attribute(std::string_view name) const;
    [[nodiscard]] const std::unordered_map<std::string, std::string>& attributes() const noexcept;

private:
    std::string tag_name_;
    std::unordered_map<std::string, std::string> attributes_;
};

class Text final : public Node {
public:
    explicit Text(std::string data);
    [[nodiscard]] const std::string& data() const noexcept;
    void set_data(std::string data);

private:
    std::string data_;
};

} // namespace iguana::dom
