## Overview
Cthulhu is a low-level, statically typed, functional programming language.
It is designed to be suitable for program transformation, testing, and verification.
This repository implements the compiler toolchain for the JavaScript dialect of Cthulhu.

Currently, two compilers are being implemented:
- **js2ct** - compiles Javascript into Cthulhu
- **ct2qjs** - lowers Cthulhu into QuickJS bytecode


JavaScript goes through both of them, and `bcrun` runs the result:

```text
file.js ──js2ct──▶ file.ct ──ct2qjs──▶ file.qbc ──bcrun──▶ result
```

## Build

You need CMake 3.14 or newer, Git, and a compiler with C++20 `std::format` (GCC 13 or
newer). The first configuration downloads QuickJS, pinned to a fixed revision.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
```

```bash
cmake --build build -j 8
```

## Usage

Compile JavaScript to Cthulhu, Cthulhu to bytecode, and run it:

```bash
./build/js2ct test/js2ct/e2e/fib.js -o fib.ct
```

```bash
./build/ct2qjs fib.ct -p src/cthu_core/js_dial -o fib.qbc
```

```bash
./build/bcrun fib.qbc
```

`ct2qjs` also accepts hand-written Cthulhu, for example the programs in `test/ct2qjs/demo`.
`./build/js2ct -h` lists options that print the intermediate representations.

## Tests

```bash
test/run_all.sh
```

runs all suites. `test/run_all.sh --fuzz` adds two random tests, which need Python 3: one
compares `js2ct` and `ct2qjs` with QuickJS on generated programs, the other feeds corrupted
files to `ct2qjs`. The scripts use the binaries in `build/`; set `JS2CT=`, `CT2QJS=`,
`BCRUN=` or `QJS=` to use others.

## Documentation

- [docs/ct2qjs.md](docs/ct2qjs.md): the Cthulhu dialect, its operations, and how `ct2qjs` works
- [docs/js_dialect_showcase.md](docs/js_dialect_showcase.md): JavaScript programs and the
  Cthulhu that `js2ct` generates for them

## Repository Structure
```text
src/
├── asm/         # Low-level assembly IR used for QuickJS bytecode emission
├── bytecode/    # QuickJS bytecode definitions and utilities
├── common/      # Shared utilities and infrastructure
├── ct2qjs/      # Cthulhu → QuickJS compiler
├── cthu_core/   # Core definitions for the Cthulhu JavaScript dialect
├── js2ct/       # JavaScript → Cthulhu compiler
test/            # Test suites and fuzzers
```
