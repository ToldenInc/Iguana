#include <iguana/core/node.hpp>
#include <cstddef>
#include <utility>

namespace iguana::dom {

Node::Node(NodeType type) : type_(type) {}
Node::~Node() = default;

NodeType Node::type() const noexcept { return type_; }
Node* Node::parent() noexcept { return parent_; }
const Node* Node::parent() const noexcept { return parent_; }

const std::vector<std::unique_ptr<Node>>& Node::children() const noexcept {
    return children_;
}
std::size_t Node::child_count() const noexcept { return children_.size(); }

bool Node::can_have_children() const noexcept {
    return type_ == NodeType::Document || type_ == NodeType::Element;
}

bool Node::is_ancestor_of(const Node* candidate) const noexcept {
    for (auto* current = candidate; current != nullptr; current = current->parent_) {
        if (current == this) return true;
    }
    return false;
}

bool Node::append_child(std::unique_ptr<Node> child) {
    if (!child || !can_have_children()) return false;
    if (child->parent_ != nullptr || child.get() == this || child->is_ancestor_of(this)) {
        return false;
    }
    child->parent_ = this;
    children_.push_back(std::move(child));
    return true;
}

std::unique_ptr<Node> Node::remove_child(std::size_t index) {
    if (index >= children_.size()) return nullptr;
    auto child = std::move(children_[index]);
    children_.erase(children_.begin() + static_cast<std::ptrdiff_t>(index));
    child->parent_ = nullptr;
    return child;
}

Document::Document() : Node(NodeType::Document) {}

Element::Element(std::string tag_name)
    : Node(NodeType::Element), tag_name_(std::move(tag_name)) {}
const std::string& Element::tag_name() const noexcept { return tag_name_; }

void Element::set_attribute(std::string name, std::string value) {
    attributes_.insert_or_assign(std::move(name), std::move(value));
}
bool Element::has_attribute(std::string_view name) const {
    return attributes_.find(std::string(name)) != attributes_.end();
}
const std::string* Element::attribute(std::string_view name) const {
    const auto it = attributes_.find(std::string(name));
    return it == attributes_.end() ? nullptr : &it->second;
}
const std::unordered_map<std::string, std::string>& Element::attributes() const noexcept {
    return attributes_;
}

Text::Text(std::string data) : Node(NodeType::Text), data_(std::move(data)) {}
const std::string& Text::data() const noexcept { return data_; }
void Text::set_data(std::string data) { data_ = std::move(data); }

} // namespace iguana::dom
