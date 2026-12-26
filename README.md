# opensal

A program's **surfaces** upon a screen it shares: how it has a window, draws in it, and learns what a person did there.
(Not an "operating system abstraction layer": the *s* is for surface.)

A standard of [OpenLifa](https://github.com/openlifa). A program that speaks it is the same upon another system's desktop, upon one of its
own, and in memory where nobody looks. The specification, and its C++ modules.

[![CI](https://github.com/openlifa/opensal/actions/workflows/ci.yml/badge.svg?event=pull_request)](https://github.com/openlifa/opensal/actions/workflows/ci.yml)
[![spec](https://img.shields.io/badge/spec-0.8%20draft-blue)](SPEC.md)
[![code](https://img.shields.io/badge/code-Apache--2.0-green)](LICENSE)
[![text](https://img.shields.io/badge/text-CC%20BY--SA%204.0-lightgrey)](LICENSE-SPEC)

```toml
[dependencies]
openlifa.opensal = { git = "https://github.com/openlifa/opensal.git", rev = "<commit>" }   # until it is indexed
```

```cpp
import opensal.surface;

using namespace opensal::surface;
const auto bytes = encode(Open{.surface = 1, .title = "A window", .name = "example", .width = 640, .height = 480});
```

| Path | What it holds |
|---|---|
| [SPEC.md](SPEC.md) | the specification (normative) |
| [src/opensal.cppm](src/opensal.cppm) | `opensal`: the parts, measures, the names of cursors, where a popup goes |
| [src/surface.cppm](src/surface.cppm) | `opensal.surface`: what a program and a provider say to each other |
| [src/keys.cppm](src/keys.cppm) | `opensal.keys`: what a key is on a person's keyboard |
| [src/stream.cppm](src/stream.cppm) | `opensal.stream`: the same over a stream of bytes, with LZ4 |
| [tests/cts/](tests/cts/) | the conformance suite, a package of its own (`opensal-conformance`) |

## What it is not

- Not an implementation: [luban-os/osal](https://github.com/luban-os/osal) is one.
- Not a device: a display and a keyboard are [openhal](https://github.com/openlifa/openhal)'s, which it stands upon.
- Not a desktop: notifications, the tray and choosing files are services of one.

## Build and test

```bash
mcpp test --workspace
```

## License

The code is [Apache-2.0](LICENSE), the specification's text [CC BY-SA 4.0](LICENSE-SPEC).
