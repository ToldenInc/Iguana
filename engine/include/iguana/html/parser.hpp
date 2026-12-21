#pragma once

#include <memory>
#include <string_view>

namespace iguana::dom { class Document; }

namespace iguana::html {

// Initial, deliberately limited HTML parser.
// Supports ordinary start/end tags, attributes, text, comments and common void tags.
// It is not yet an implementation of the WHATWG HTML parsing algorithm.
class Parser final {
public:
    [[nodiscard]] std::unique_ptr<dom::Document> parse(std::string_view source) const;
};

} // namespace iguana::html
