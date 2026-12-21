#include <iguana/html/parser.hpp>
#include <iguana/core/node.hpp>

#include <algorithm>
#include <cctype>
#include <iterator>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace iguana::html {
namespace {

bool is_space(char c) {
    return std::isspace(static_cast<unsigned char>(c)) != 0;
}

std::string lower_ascii(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return value;
}

bool is_void_tag(std::string_view tag) {
    static constexpr std::string_view tags[] = {
        "area", "base", "br", "col", "embed", "hr", "img", "input",
        "link", "meta", "param", "source", "track", "wbr"
    };
    return std::find(std::begin(tags), std::end(tags), tag) != std::end(tags);
}

class TreeBuilder {
public:
    TreeBuilder() : document_(std::make_unique<dom::Document>()) {
        stack_.push_back(document_.get());
    }

    std::unique_ptr<dom::Document> finish() { return std::move(document_); }

    void text(std::string value) {
        if (value.empty()) return;
        auto node = std::make_unique<dom::Text>(std::move(value));
        (void)stack_.back()->append_child(std::move(node));
    }

    void start_tag(std::string name,
                   std::vector<std::pair<std::string, std::string>> attributes,
                   bool self_closing) {
        name = lower_ascii(std::move(name));
        auto element = std::make_unique<dom::Element>(name);
        for (auto& [key, value] : attributes) {
            element->set_attribute(lower_ascii(std::move(key)), std::move(value));
        }
        auto* raw = element.get();
        if (!stack_.back()->append_child(std::move(element))) return;
        if (!self_closing && !is_void_tag(name)) stack_.push_back(raw);
    }

    void end_tag(std::string name) {
        name = lower_ascii(std::move(name));
        for (std::size_t i = stack_.size(); i > 1; --i) {
            auto* node = stack_[i - 1];
            if (node->type() == dom::NodeType::Element &&
                static_cast<dom::Element*>(node)->tag_name() == name) {
                stack_.resize(i - 1);
                return;
            }
        }
    }

private:
    std::unique_ptr<dom::Document> document_;
    std::vector<dom::Node*> stack_;
};

class Tokenizer {
public:
    Tokenizer(std::string_view input, TreeBuilder& builder)
        : input_(input), builder_(builder) {}

    void run() {
        while (position_ < input_.size()) {
            if (starts_with("<!--")) {
                skip_comment();
            } else if (input_[position_] == '<' && position_ + 1 < input_.size()
                       && input_[position_ + 1] == '/') {
                parse_end_tag();
            } else if (input_[position_] == '<' && position_ + 1 < input_.size()
                       && is_name_start(input_[position_ + 1])) {
                parse_start_tag();
            } else {
                parse_text();
            }
        }
    }

private:
    bool starts_with(std::string_view token) const {
        return input_.substr(position_, token.size()) == token;
    }

    static bool is_name_start(char c) {
        return std::isalpha(static_cast<unsigned char>(c)) != 0;
    }

    static bool is_name_char(char c) {
        const auto u = static_cast<unsigned char>(c);
        return std::isalnum(u) != 0 || c == '-' || c == '_' || c == ':';
    }

    void skip_space() {
        while (position_ < input_.size() && is_space(input_[position_])) ++position_;
    }

    std::string read_name() {
        const auto begin = position_;
        while (position_ < input_.size() && is_name_char(input_[position_])) ++position_;
        return std::string(input_.substr(begin, position_ - begin));
    }

    void skip_comment() {
        position_ += 4;
        const auto end = input_.find("-->", position_);
        position_ = end == std::string_view::npos ? input_.size() : end + 3;
    }

    void parse_text() {
        const auto begin = position_;
        while (position_ < input_.size() && input_[position_] != '<') ++position_;
        builder_.text(std::string(input_.substr(begin, position_ - begin)));
    }

    void parse_end_tag() {
        position_ += 2;
        skip_space();
        auto name = read_name();
        const auto close = input_.find('>', position_);
        position_ = close == std::string_view::npos ? input_.size() : close + 1;
        if (!name.empty()) builder_.end_tag(std::move(name));
    }

    void parse_start_tag() {
        ++position_;
        auto name = read_name();
        std::vector<std::pair<std::string, std::string>> attributes;
        bool self_closing = false;

        while (position_ < input_.size()) {
            skip_space();
            if (position_ >= input_.size()) break;
            if (input_[position_] == '>') {
                ++position_;
                break;
            }
            if (input_[position_] == '/' && position_ + 1 < input_.size()
                && input_[position_ + 1] == '>') {
                position_ += 2;
                self_closing = true;
                break;
            }

            const auto before = position_;
            auto key = read_name();
            if (key.empty()) {
                ++position_;
                continue;
            }
            skip_space();
            std::string value;
            if (position_ < input_.size() && input_[position_] == '=') {
                ++position_;
                skip_space();
                if (position_ < input_.size() &&
                    (input_[position_] == '"' || input_[position_] == '\'')) {
                    const char quote = input_[position_++];
                    const auto value_begin = position_;
                    while (position_ < input_.size() && input_[position_] != quote) ++position_;
                    value = std::string(input_.substr(value_begin, position_ - value_begin));
                    if (position_ < input_.size()) ++position_;
                } else {
                    const auto value_begin = position_;
                    while (position_ < input_.size() && !is_space(input_[position_])
                           && input_[position_] != '>') ++position_;
                    value = std::string(input_.substr(value_begin, position_ - value_begin));
                }
            }
            attributes.emplace_back(std::move(key), std::move(value));
            if (position_ == before) ++position_;
        }
        if (!name.empty()) builder_.start_tag(std::move(name), std::move(attributes), self_closing);
    }

    std::string_view input_;
    TreeBuilder& builder_;
    std::size_t position_ { 0 };
};

} // namespace

std::unique_ptr<dom::Document> Parser::parse(std::string_view source) const {
    TreeBuilder builder;
    Tokenizer tokenizer(source, builder);
    tokenizer.run();
    return builder.finish();
}

} // namespace iguana::html
