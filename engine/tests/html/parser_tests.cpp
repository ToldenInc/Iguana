#include <iguana/core/node.hpp>
#include <iguana/html/parser.hpp>

#include <cassert>

using namespace iguana;

int main() {
    html::Parser parser;
    auto document = parser.parse(
        "<!doctype html><html lang='en'><body>"
        "<h1 id=\"title\">Hello Iguana!</h1><!-- note -->"
        "<p class=lead>First browser milestone.</p><br>"
        "</body></html>");

    assert(document);
    assert(document->child_count() == 1);
    const auto* html_element = static_cast<const dom::Element*>(document->children()[0].get());
    assert(html_element->tag_name() == "html");
    assert(html_element->attribute("lang") && *html_element->attribute("lang") == "en");

    const auto* body = static_cast<const dom::Element*>(html_element->children()[0].get());
    assert(body->tag_name() == "body");
    assert(body->child_count() == 3);

    const auto* heading = static_cast<const dom::Element*>(body->children()[0].get());
    assert(heading->tag_name() == "h1");
    assert(heading->attribute("id") && *heading->attribute("id") == "title");
    assert(heading->child_count() == 1);
    const auto* heading_text = static_cast<const dom::Text*>(heading->children()[0].get());
    assert(heading_text->data() == "Hello Iguana!");

    const auto* paragraph = static_cast<const dom::Element*>(body->children()[1].get());
    assert(paragraph->attribute("class") && *paragraph->attribute("class") == "lead");
    const auto* br = static_cast<const dom::Element*>(body->children()[2].get());
    assert(br->tag_name() == "br");
    assert(br->child_count() == 0);
    return 0;
}
