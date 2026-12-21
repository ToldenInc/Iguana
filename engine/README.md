# Iguana Engine — Phase 2

A standalone C++20 engine subtree, independent of Qt/KDE at its core.

## Build (Visual Studio 2022 x64)

```powershell
cmake -S engine -B build/iguana-engine -G "Visual Studio 17 2022" -A x64
cmake --build build/iguana-engine --config Debug
ctest --test-dir build/iguana-engine -C Debug --output-on-failure
```

## Included

- DOM `Document`, `Element`, and `Text` nodes
- Element attribute storage
- Basic HTML tokenizer and tree builder
- Start/end tags, quoted and unquoted attributes, text, comments
- Common void elements (`br`, `img`, `input`, etc.)
- Small recovery behavior for mismatched closing tags
- Unit tests for DOM and parser behavior

## Known limitations (intentional)

This is an early parser scaffold, **not an HTML5/WHATWG-compliant parser**.
It currently ignores doctypes, does not decode character references, does not
implement raw-text/RCDATA states, implied elements, foster parenting, template
contents, namespaces, or the full error-recovery rules. It also does not yet
handle script execution. Do not use it as a security boundary or for hostile
untrusted HTML.

The next step is to add a real token model and implement the WHATWG tokenizer
and tree-construction algorithms incrementally, validating against web-platform-tests.
