#include <iguana/core/node.hpp>
#include <cassert>
#include <memory>

using namespace iguana::dom;

int main() {
    Document document;
    auto html = std::make_unique<Element>("html");
    auto* html_ptr = html.get();
    assert(document.append_child(std::move(html)));
    assert(document.child_count() == 1);
    assert(html_ptr->parent() == &document);

    auto body = std::make_unique<Element>("body");
    auto* body_ptr = body.get();
    assert(html_ptr->append_child(std::move(body)));
    auto text = std::make_unique<Text>("Hello Iguana");
    auto* text_ptr = text.get();
    assert(body_ptr->append_child(std::move(text)));
    assert(text_ptr->data() == "Hello Iguana");
    assert(!text_ptr->append_child(std::make_unique<Text>("invalid")));

    auto removed = body_ptr->remove_child(0);
    assert(removed && removed->parent() == nullptr);
    assert(body_ptr->remove_child(99) == nullptr);

    html_ptr->set_attribute("lang", "en");
    assert(html_ptr->has_attribute("lang"));
    assert(html_ptr->attribute("lang") && *html_ptr->attribute("lang") == "en");
    return 0;
}
