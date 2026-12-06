# Falx

A small, simple tree walking scripting language implemented in C++23.

[![CI](https://github.com/SharkBlocks00/Falx/actions/workflows/ci.yml/badge.svg)](https://github.com/SharkBlocks00/Falx/actions/workflows/ci.yml)
[![License: Apache 2.0](https://img.shields.io/badge/license-Apache--2.0-blue.svg)](LICENSE)
[![Version](https://img.shields.io/badge/version-0.3.0-yellow.svg)](CHANGELOG.md)
[![C++](https://img.shields.io/badge/C%2B%2B-23-blue.svg)](https://isocpp.org)
[![Status](https://img.shields.io/badge/status-experimental-red.svg)](#project-status)

Falx is a dynamically typed, C like scripting language with structs, first class functions, and closures.

## Features

- Variables with `let` and `const`
- First class functions and closures
- Structs with fields, default values, and methods
- Arrays with literals and built in methods
- Maps with literals and built in methods
- Control flow: `if` / `elseif` / `else`, `while`, `foreach`
- `break`, `continue`, `return`
- Native string and number types with built in methods
- A handful of built in functions: `output`, `request`, `typeof`
- Modularization of `.flx` files supported for large programs

See [`tests/programs`](tests/programs) for large example scripts.

## Getting started

Falx needs a C++23 compiler (GCC 13+, Clang 16+ or MSVC 2022) and CMake 3.20+. It has no external dependencies.

```bash
git clone https://github.com/SharkBlocks00/Falx.git
cd Falx
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

Run a script:

```bash
./build/falx run path/to/script.flx
```

Start the REPL (type `exit();` to leave):

```bash
./build/falx
```

Check the version:

```bash
./build/falx --version
```

Run the test suite (from the repository root, or via `ctest --test-dir build`):

```bash
./build/falx test
```

## Project status

Falx is an experimental language and under active, early development. The language, its syntax and its standard library 
should all be considered unstable and subject to breaking changes without any notice. It is not yet 
recommended for anything beyond experimentation.

## Contributing

Contributions, bug reports and ideas are very much welcome. Please read [`CONTRIBUTING.md`](CONTRIBUTING.md) 
before opening a pull request, and note this project follows a [Code of Conduct](CODE_OF_CONDUCT.md).

## Security

To report a security issue, please see [`SECURITY.md`](SECURITY.md).

## License

Falx is licensed under the [Apache License 2.0](LICENSE).
