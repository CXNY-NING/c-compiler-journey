# Sub_C

[简体中文](README.md) · **English**

[![CI](https://github.com/CXNY-NING/c-compiler-journey/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/CXNY-NING/c-compiler-journey/actions/workflows/ci.yml)
![C++14](https://img.shields.io/badge/C%2B%2B-14-00599C)
![Target](https://img.shields.io/badge/x86--64-GNU%20as-355E3B)
[![License](https://img.shields.io/badge/license-GPL--3.0-blue)](LICENSE)

Sub_C is a teaching compiler written in C++14. It translates a subset of C into x86-64 GNU assembly. Start with the program below, change `42` to `6 * 7`, and compare the tokens, syntax tree and assembly.

[Language reference](docs/LANGUAGE.md) · [Examples](examples/) · [Testing](docs/TESTING.md) · [Architecture](docs/ARCHITECTURE.md) · [Changelog](CHANGELOG.md)

The reference guides and compiler diagnostics are in Chinese. The commands, examples and expected results below are enough to run the compiler and test your own programs.

## Build and run

On x86-64 Ubuntu or WSL Ubuntu, install Git, Bash and the GNU toolchain with `sudo apt install git bash build-essential cpp coreutils diffutils`. The executable keeps its `.exe` suffix on Linux.

```bash
git clone https://github.com/CXNY-NING/c-compiler-journey.git
cd c-compiler-journey
./build.sh
./build/cwj.exe -S -o hello.s examples/01_hello.c
gcc hello.s -o hello
./hello
```

Here is [01_hello.c](examples/01_hello.c). It prints `42` on one line.

```c
int main() {
    print 42;
    return 0;
}
```

Sub_C writes `hello.s`. Look for `main` to see the constant load and the call to the integer printer. GCC assembles and links the result. To try your own program, substitute its path for `examples/01_hello.c`. Declare objects first and assign values in separate statements. Use braces around control-flow bodies.

## Chapter 37 baseline

| Feature | Try it |
| --- | --- |
| Integer operations, characters, strings and short-circuit logic | [Arithmetic](examples/02_arithmetic.c), [side effects](tests/cases/input23) |
| if/else, while, for, do-while, break, continue and switch | [Loops](examples/03_control_flow.c), [nested branches](tests/cases/input30) |
| Prototypes, recursion and System V register/stack arguments | [Factorial](examples/05_recursion.c), [eight arguments](tests/cases/input24) |
| Globals, local objects, pointers and fixed one-dimensional arrays | [Arrays](examples/06_arrays.c), [pointers](examples/07_pointers.c) |
| struct, union, enum and typedef | [Record members](examples/08_struct.c), [layout](tests/cases/input25) |
| Optional GNU cpp on Linux and WSL | [Header and macro input](tests/cases/input27) |

## Inspect a compilation

```mermaid
flowchart LR
  A[Source] --> B[Scanner]
  A -. optional .-> C[GNU cpp]
  C --> B
  B --> D[Parser and type checks]
  D <--> E[Symbols]
  D --> F[Typed AST]
  F --> G[x86-64 assembly]
  G --> H[GCC and linker]
  B -.-> I[Token dump]
  F -.-> J[AST dump]
```

```bash
./build/cwj.exe --dump-tokens examples/01_hello.c
./build/cwj.exe --dump-ast examples/01_hello.c
./build/cwj.exe examples/10_diagnostics.c
```

The first two commands dump tokens and a typed syntax tree without emitting assembly. The last command deliberately exits with status 1. The diagnostic points to line 4, column 11 and suggests replacing `totl` with `total`.

```text
examples/10_diagnostics.c:第4行，第11列: error: 变量 'totl' 未声明 [E300]
      print totl;
            ^
examples/10_diagnostics.c:第4行，第11列: note: 是否想输入 'total'？
```

## Origins and project contributions

The scanner, parser, type machinery and assembly backend follow the [DoctorWkt/acwj](https://github.com/DoctorWkt/acwj) tutorial through the main features of chapter 37. See the [GPL-3.0 license](LICENSE).

| Work in this repository | Why it helps |
| --- | --- |
| Numbered diagnostics, expected-token sets, spelling suggestions and parser recovery | Find the failing token and diagnose multiple mistakes in one pass. |
| A local do-while extension and source-located token and AST dumps | Trace post-test loops and inspect precedence directly. |
| Buffered assembly output | A source error leaves the last successful output intact. |
| Shell, CMake and Visual Studio build integration, snapshots and execution tests | Detect changes to generated text and check actual behavior separately. |

## Reproduce the checks

After building, run these commands from the repository root.

```bash
./tests/run.sh
./tests/run_native.sh
./tests/run_demo.sh all
./examples/run_examples.sh
```

On x86-64 WSL Ubuntu with g++ 13.3.0, all 106 regression checks, 29 execution cases and seven demo groups passed. Nine examples produced the expected output. The tenth passed by reporting E300 and producing no assembly. The suites share inputs. Run `./tests/run_demo.sh 4` to inspect the record example on its own.

## Scope

`Sub_C/` contains the compiler, `examples/` the tutorials, `tests/` the fixtures and `docs/` the guides. The frozen subset excludes floating point, sizeof, multidimensional arrays, ternary expressions, object initializers and general system headers. Benchmarking comes next, followed by planned AST and IR work. Sub_C does not yet implement optimization levels or claim a speedup.
