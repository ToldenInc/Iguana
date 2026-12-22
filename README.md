# Iguana

Iguana is an independent browser-engine project built from the existing KHTML
source tree. The DOM, HTML tokenizer/parser, CSS implementation, render tree,
image pipeline, SVG implementation, and KJS integration remain in `engine/`.
Iguana does not use Chromium, Blink, or WebKit as a rendering backend.

## Current foundation

This repository is a fork of KDE KHTML. The engine implementation is the
existing KHTML code under `engine/`; it is not the small replacement DOM/parser
that was briefly added under `engine/`. That parallel scaffold has been
removed.

The first porting phase is to separate the engine from its original KDE
application/plugin integration, then replace platform and framework
dependencies incrementally while retaining the existing engine algorithms.

## Build status

The current source still depends on Qt 5, KDE Frameworks 5, and KJS. The
Windows 10/11 port is in progress; this repository should not yet be considered
a standalone Windows browser engine.

The legacy KParts plugin modules are disabled by default. They can be enabled
for compatibility with existing KDE hosts using:

```sh
cmake -S . -B build -DIGUANA_BUILD_KDE_PARTS=ON
```

A normal configure currently still requires the existing KHTML build
dependencies. Disabling the plugin modules does not yet remove every KDE
dependency from the core library.

## Source layout

- `engine/dom/`, `engine/xml/`: DOM and XML document model
- `engine/html/`: HTML elements, tokenizer, parser, and media elements
- `engine/css/`: CSS parsing and style resolution
- `engine/rendering/`: layout and render tree
- `engine/svg/`: SVG implementation
- `engine/ecma/`, `engine/xpath/`: KJS bindings and XPath
- `engine/platform/`, `engine/imload/`: platform graphics and image loading

## Direction

The target platform is Windows 10 and Windows 11. Work should preserve and
modernize these existing KHTML subsystems rather than introducing parallel
implementations. KDE-specific host integration is being isolated first; Qt
and KJS replacement/decoupling will follow as separate, testable changes.

KHTML's original licensing notices and license files are retained.

## SpiderMonkey JavaScript backend

The SpiderMonkey runtime is being introduced alongside the existing KHTML/KJS
binding layer so that the DOM and generated Web bindings can be migrated
incrementally without breaking the renderer.

To compile the initial runtime scaffold, configure with
`-DIGUANA_ENABLE_SPIDERMONKEY=ON` and install a SpiderMonkey development
package exposing one of the supported pkg-config modules (`mozjs-140`,
`mozjs-128`, or `mozjs-115`). This option is currently opt-in: existing
page scripts still use the legacy KJS interpreter until the DOM, event,
timer, and generated interface bindings have been ported to SpiderMonkey.
