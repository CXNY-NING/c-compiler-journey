# Sub_C

**A C subset compiler with structured diagnostics, compiler inspection and automated verification**

[![CI](https://github.com/CXNY-NING/c-compiler-journey/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/CXNY-NING/c-compiler-journey/actions/workflows/ci.yml)
![C++14](https://img.shields.io/badge/C%2B%2B-14-00599C)
![Target](https://img.shields.io/badge/x86--64-GNU%20as-355E3B)
[![License](https://img.shields.io/badge/license-GPL--3.0-blue)](LICENSE)

[简体中文](README.md) | **English**

[Overview](#1-project-overview) · [Language features](#2-language-features) · [Contributions](#3-independent-extensions-and-improvements) · [Tests](#5-testing-and-verification) · [Quick start](#6-reproducing-the-results)

## 1. Project overview

Sub_C is a compiler written in C++14 for a subset of C. It translates source programs into x86-64 assembly. The GNU toolchain assembles and links the result into a runnable program.

I started this project while studying compiler design. As I learned about lexical analysis, parsing, semantic checks and code generation, I wanted to build a compiler to understand how a high-level program becomes machine instructions, step by step.

I used Warren Toomey’s open-source project [A Compiler Writing Journey (acwj)](https://github.com/DoctorWkt/acwj) as my starting point. I worked through the tutorial, reproduced the main compiler features and added my own extensions and engineering improvements.

I have integrated the main features through chapter 37. The compiler handles basic types, pointers, arrays, function calls, recursion, structures, unions, enumerations and control flow, from source analysis through assembly generation.

Beyond the core compiler, I focused on five areas.

- **Diagnostics and recovery.** I added source locations, context, spelling suggestions, expected-token sets and recovery from multiple errors.
- **Compiler inspection.** Token and abstract syntax tree dumps expose the intermediate results of scanning and parsing.
- **Language extensions.** I implemented do-while loops across the scanner, parser and code generator.
- **Reliability.** Buffered output preserves an existing assembly file when the source fails to compile.
- **Engineering and verification.** Automated checks cover tokens, assembly, diagnostics and the behavior of compiled programs.

I have frozen the language subset. The next phase of my work will explore optimization, intermediate representations and performance measurement.

### Project at a glance

| Item | Current status |
|---|---|
| Implementation | C++14 |
| Input | C subset with local extensions |
| Target | x86-64 |
| Output | GNU assembly |
| Parsing | Handwritten recursive descent and precedence climbing |
| Calling convention | System V AMD64 ABI |
| Keywords | 20 |
| Regression checks | 106 passed |
| Execution tests | 29 passed |
| Continuous integration | GitHub Actions |
| Release | [ch37-baseline](https://github.com/CXNY-NING/c-compiler-journey/releases/tag/ch37-baseline) |

---

## 2. Language features

Sub_C can compile small programs that combine functions, recursion, arrays, pointers, compound types and nested control flow.

### 2.1 Syntax overview

| Category | Supported features |
|---|---|
| Basic types | `char`, `int`, `long`, `void` |
| Declarations | Global and local objects, multiple declarators |
| Literals | Integers, characters and strings |
| Arithmetic | `+ - * / %` |
| Comparisons | `== != > < >= <=` |
| Logic | `&&`, `\|\|`, `!`, short-circuit evaluation |
| Bitwise | `&`, `\|`, `^`, `~`, `<<`, `>>` |
| Updates | Prefix and postfix `++` and `--` |
| Conditionals | `if`, `else` |
| Loops | `while`, `for`, `do-while` |
| Selection | `switch`, `case`, `default` |
| Jumps | `break`, `continue`, `return` |
| Functions | Definitions, prototypes, arguments, recursion, nested calls |
| Pointers | Address-of, dereferencing, arithmetic, multiple levels |
| Arrays | Fixed one-dimensional arrays and subscripts |
| Types and aliases | `struct`, `union`, `enum`, `typedef` |
| Output | Built-in `print` and external `printf` calls |
| Preprocessing | Optional GNU cpp, macros and includes |

### 2.2 Functions and recursion

This program computes a factorial recursively.

```c
int factorial(int n) {
    if (n <= 1) {
        return 1;
    }

    return n * factorial(n - 1);
}

int main() {
    print factorial(5);
    return 0;
}
```

Output

```text
120
```

This example exercises function definitions, parameter passing, branching, recursive calls, stack frames and return values.

Following the x86-64 System V ABI, the compiler passes the first six integer or pointer arguments in registers and the rest on the stack. It preserves live temporaries and maintains stack alignment across nested calls.

### 2.3 Pointers and memory access

```c
int main() {
    int value, *p;

    value = 8;
    p = &value;

    *p = *p + 1;

    print value;
    return 0;
}
```

Output

```text
9
```

The object type determines the width of a load or store. Pointer offsets scale with the size of the pointed-to type.

| Type | Width on this target |
|---|---:|
| `char` | 1 byte |
| `int` | 4 bytes |
| `long` | 8 bytes |
| Pointer | 8 bytes |

### 2.4 Structures and type aliases

```c
typedef int Score;

struct Pair {
    int first;
    int second;
};

int main() {
    struct Pair item;
    struct Pair *p;
    Score total;

    p = &item;

    item.first = 11;
    p->second = 31;

    total = p->first + item.second;

    print total;
    return 0;
}
```

Output

```text
42
```

The compiler registers compound types, lays out their members, applies alignment requirements and computes field offsets.

### 2.5 Control flow

```c
int main() {
    int i, sum;

    sum = 0;

    for (i = 1; i <= 5; i++) {
        if (i == 3) {
            continue;
        }

        sum = sum + i;
    }

    print sum;

    do {
        sum--;
    } while (sum > 10);

    print sum;

    return 0;
}
```

Output

```text
12
10
```

The compiler supports nested loops, conditional jumps and switch fall-through. It tracks distinct jump targets for nested control-flow constructs.

For syntax, precedence, examples and limitations, see the following resources.

- [Sub_C language reference (Chinese)](docs/LANGUAGE.md)
- [Example programs](examples/)

---

## 3. Independent extensions and improvements

As I worked through the tutorial, I ran into several practical questions beyond generating correct target code.

How can the compiler help someone locate a mistake? When the assembly is wrong, how can I tell which stage introduced the error? After I change an existing feature, how do I know that older programs still work?

These questions guided the following additions to my implementation.

### 3.1 Structured diagnostics

Early error messages often indicated that something had gone wrong but left me searching for the location and cause.

I designed a common diagnostic module. The scanner records token locations and passes them on to the parser and semantic checks.

Consider the following program.

```c
int main() {
    int total;
    total = 42;
    print totl;
    return 0;
}
```

The variable `total` is misspelled as `totl`. The compiler reports the undeclared name at line 4, column 11 and suggests `total`. Here is the original output in Chinese.

```text
examples/10_diagnostics.c:第4行，第11列: error: 变量 'totl' 未声明 [E300]
      print totl;
            ^
examples/10_diagnostics.c:第4行，第11列: note: 是否想输入 'total'？
```

Each report identifies the file, line, column and error type, with the relevant source and a suggested correction when available.

#### Implementation

- A common reporting interface.
- Four levels of severity — fatal, error, warning and note.
- Error codes grouped by category.
- Source excerpts with a caret marking the failing token.
- Spelling suggestions from the symbol table.
- Error counting and a reporting limit.

[diag.cpp](Sub_C/diag.cpp) · [symbol.cpp](Sub_C/symbol.cpp)

### 3.2 Expected tokens and recovery with FIRST and FOLLOW sets

When a token fails to match a grammar rule, the parser needs to determine which tokens could legally appear there.

I applied the ideas behind FIRST and FOLLOW sets to the recursive-descent parser, keeping expected-token sets for different positions in the grammar to produce more specific error messages.

I also implemented panic-mode recovery.

```mermaid
flowchart TD
    A[Read token] --> B{Matches grammar?}
    B -->|Yes| C[Continue parsing]
    B -->|No| D[Find expected tokens]
    D --> E[Report diagnostic]
    E --> F[Find a synchronization point]
    F --> G{Can parsing continue?}
    G -->|Yes| A
    G -->|No| H[Stop parsing and report errors]
```

After a syntax error, the parser looks for a suitable boundary such as a semicolon or brace and tries to resume analysis.

This lets the compiler do the following.

- Report multiple errors in a single invocation.
- Reduce cascading diagnostics.
- List expected tokens for the current context.
- Stop reporting when the error limit is reached.
- Withhold assembly output after compilation errors.

[expect.cpp](Sub_C/expect.cpp) · [stmt.cpp](Sub_C/stmt.cpp)

### 3.3 Inspecting the compilation process

I added intermediate dumps so I could see how each compiler stage worked as I studied it and narrow down the source of bugs.

Consider this program.

```c
int main() {
    print 42;
    return 0;
}
```

#### Inspect the tokens

```bash
./build/cwj.exe --dump-tokens examples/01_hello.c
```

Excerpt from the actual output

```text
1:1     int         int
1:5     标识符      main
1:9     (           (
1:10    )           )
1:12    {           {
2:5     print       print
2:11    整数        42
2:13    ;           ;
3:5     return      return
3:12    整数        0
```

#### Inspect the abstract syntax tree

```bash
./build/cwj.exe --dump-ast examples/01_hello.c
```

Actual output

```text
func @1:1 type=0 id=0
  glue @3:5 type=0
    print_op @2:5 type=0
      I_value @2:11 type=4 value=42
    return @3:5 type=0
      I_value @3:12 type=4 value=0
```

The tree has the following structure.

```mermaid
flowchart TD
    A[Function main] --> B[Glue]
    B --> C[Print]
    B --> D[Return]
    C --> E[Integer 42]
    D --> F[Integer 0]
```

These views help isolate problems at each stage.

| What to inspect | What to check |
|---|---|
| Tokens | Keywords, numbers and operators |
| AST | Precedence, associativity and control flow |
| Assembly | Instruction selection, addressing and registers |
| Output | Observable program behavior |

I plan to use the same views to compare program structure before and after optimization.

### 3.4 Extending the language with do-while

I extended my implementation of the tutorial compiler with do-while loops.

```c
int main() {
    int i;

    i = 0;

    do {
        print i;
        i++;
    } while (i < 3);

    return 0;
}
```

Expected output

```text
0
1
2
```

A while loop checks its condition before the body. A do-while loop executes the body first, even when the initial condition is false.

```mermaid
flowchart LR
    subgraph While
        A[Check condition] -->|True| B[Run body]
        B --> A
        A -->|False| C[Exit]
    end

    subgraph DoWhile
        D[Run body] --> E[Check condition]
        E -->|True| D
        E -->|False| F[Exit]
    end
```

Implementing this construct required changes across the compiler.

| Stage | Change |
|---|---|
| Scanning | Recognize the do keyword |
| Parsing | Parse the body and trailing condition |
| AST | Add a dedicated loop node |
| Code generation | Emit a conditional back edge after the body |
| Control flow | Resolve break and continue targets |
| Regression tests | Check iteration counts and exits |

This was my opportunity to follow a new language feature all the way from a grammar rule to emitted instructions.

### 3.5 Protecting existing output

Opening the destination for writing too early can destroy the last valid assembly file before the compiler discovers a syntax or semantic error.

I added a temporary output stream to address this problem.

```mermaid
flowchart TD
    A[Start compilation] --> B[Open temporary stream]
    B --> C[Generate assembly]
    C --> D{Compilation errors?}
    D -->|Yes| E[Discard temporary output]
    E --> F[Keep previous file]
    D -->|No| G[Write destination]
    G --> H[Compilation complete]
```

The compiler writes assembly to a temporary file and copies the content to its destination only after the source passes all checks.

Source errors therefore leave existing output intact. The final copy does not guarantee atomic replacement if a disk error occurs during the write.

### 3.6 Automated regression testing

A type-system change can affect pointer arithmetic, parameter passing, register use and the final assembly at the same time.

I built automated checks across multiple stages to catch regressions as I worked on the compiler.

```mermaid
flowchart TD
    A[Test input] --> B[Sub_C compiler]
    B --> C[Tokens]
    B --> D[Assembly]
    B --> E[Diagnostics]
    D --> F[Assemble and link]
    F --> G[Run program]
    C --> H[Compare token snapshots]
    D --> I[Compare assembly snapshots]
    E --> J[Compare diagnostics]
    G --> K[Check output and exit status]
    H --> L[Test results]
    I --> L
    J --> L
    K --> L
```

Assembly snapshots show whether generated code has changed. Execution tests check whether the resulting program behaves as expected.

Together, they give me a correctness baseline for future optimization work.

---

## 4. Compiler architecture

Sub_C uses a handwritten scanner, a recursive-descent parser and an AST-based code generator.

The diagram shows the current compilation pipeline.

```mermaid
flowchart TD
    A[C Source Code] --> B[Lexical Analysis]
    B --> C[Token Stream]
    C --> D[Syntax Analysis]
    D <--> E[Semantic Analysis]
    E <--> F[Symbol Table]
    D --> G[Abstract Syntax Tree]
    G --> H[Code Generation]
    H --> I[x86-64 Assembly]
    I --> J[Assembler and Linker]
    J --> K[Executable]

    B -.-> L[Diagnostic System]
    D -.-> L
    E -.-> L

    C -.-> M[Token Dump]
    G -.-> N[AST Dump]
```

### Core modules

| Module | Source | Responsibility |
|---|---|---|
| Driver | [main.cpp](Sub_C/main.cpp) | Options, input, output and compilation stages |
| Scanner | [scan.cpp](Sub_C/scan.cpp) | Characters, tokens and source positions |
| Expression parser | `Parser*.cpp` | Precedence and expressions |
| Statement parser | [stmt.cpp](Sub_C/stmt.cpp) | Functions, declarations and control flow |
| Syntax tree | [ast.cpp](Sub_C/ast.cpp) | Building, dumping and releasing nodes |
| Type system | [types.cpp](Sub_C/types.cpp) | Type checks and conversions |
| Symbols | [symbol.cpp](Sub_C/symbol.cpp) | Globals, locals and stack offsets |
| Code generator | [gen.cpp](Sub_C/gen.cpp) | Tree traversal and code generation |
| Backend | [cg.cpp](Sub_C/cg.cpp) | Instructions, registers and stack frames |
| Diagnostics | [diag.cpp](Sub_C/diag.cpp) | Reports, source context and positions |
| Expected sets | [expect.cpp](Sub_C/expect.cpp) | Expected tokens by parsing context |

To explore the source, start at `main.cpp` with a small input program and follow the calls through each stage.

See the [architecture and source guide (Chinese)](docs/ARCHITECTURE.md) for details.

---

## 5. Testing and verification

I rebuilt and tested the release from a fresh checkout on Linux. The GitHub Actions workflow also passed.

### 5.1 Test environment

| Component | Configuration |
|---|---|
| Operating system | Ubuntu / WSL |
| Host | x86-64 |
| Compiler | GCC / G++ 13.3.0 |
| Language standard | C++14 |
| Toolchain | GNU as / GCC |

### 5.2 Results

| Suite | Passed | Failed | Status |
|---|---:|---:|---|
| Regression checks | 106 | 0 | ✅ PASS |
| End-to-end execution | 29 | 0 | ✅ PASS |
| Demo groups | 7 | 0 | ✅ PASS |
| Example programs | 10 | 0 | ✅ PASS |

The suites share inputs, so the results are reported separately. The examples include nine successful programs and one expected diagnostic. I ran the seven demos locally.

[View the GitHub Actions run](https://github.com/CXNY-NING/c-compiler-journey/actions/runs/50599170834)

### 5.3 Representative test cases

| Case | Coverage |
|---|---|
| [input14](tests/cases/input14) | Recursion and return values |
| [input22](tests/cases/input22) | Pointers, arrays, characters and long integers |
| [input23](tests/cases/input23) | Short-circuit evaluation and increments |
| [input24](tests/cases/input24) | Eight arguments and nested calls |
| [input25](tests/cases/input25) | Structures, unions and aliases |
| [input27](tests/cases/input27) | Macro expansion and headers |
| [input30](tests/cases/input30) | Nested switches and loops |

---

## 6. Reproducing the results

### 6.1 Install dependencies

I recommend x86-64 Ubuntu or WSL Ubuntu.

```bash
sudo apt update
sudo apt install git bash build-essential cpp coreutils diffutils
```

### 6.2 Clone the repository

```bash
git clone https://github.com/CXNY-NING/c-compiler-journey.git
cd c-compiler-journey
```

To reproduce the frozen release described here, check out its tag.

```bash
git switch --detach ch37-baseline
```

### 6.3 Build the compiler

```bash
./build.sh
```

The build produces the following executable. It retains the .exe suffix on Linux.

```text
build/cwj.exe
```

### 6.4 Compile and run the first example

```bash
./build/cwj.exe -S -o hello.s examples/01_hello.c
gcc hello.s -o hello
./hello
```

Expected output

```text
42
```

### 6.5 Write your own program

Create a file named `my_program.c`.

```c
int main() {
    int i;
    int sum;

    sum = 0;

    for (i = 1; i <= 100; i++) {
        sum = sum + i;
    }

    print sum;

    return 0;
}
```

Compile with Sub_C.

```bash
./build/cwj.exe -S -o my_program.s my_program.c
```

Assemble and link with GCC.

```bash
gcc my_program.s -o my_program
```

Run the program.

```bash
./my_program
```

Expected output

```text
5050
```

Inspect how the compiler represents your program at each stage.

```bash
# Inspect tokens
./build/cwj.exe --dump-tokens my_program.c

# Inspect the abstract syntax tree
./build/cwj.exe --dump-ast my_program.c

# Read the generated assembly
cat my_program.s
```

### 6.6 Run all checks

```bash
# Regression checks
./tests/run.sh

# End-to-end execution tests
./tests/run_native.sh

# Seven demo groups
./tests/run_demo.sh all

# Verify the examples
./examples/run_examples.sh
```

### 6.7 Command-line options

| Option | Purpose |
|---|---|
| `-h`, `--help` | Show help |
| `-o <file>` | Set the assembly output file |
| `-S` | Select assembly output explicitly |
| `--dump-tokens` | Dump tokens |
| `--dump-ast`, `-T` | Dump the abstract syntax tree |
| `--cpp` | Enable GNU cpp |
| `-I <directory>` | Add a header search directory |

The [test guide (Chinese)](docs/TESTING.md) explains how to reproduce the tests and add your own cases.

---

## 7. Limitations and future work

I built this personal project to study compiler design through hands-on work with an existing open-source compiler. It implements a subset of C and does not cover the full C standard.

The following features are outside the current implementation.

- Floating-point types.
- Initializers in ordinary variable declarations.
- Multidimensional arrays.
- Explicit casts.
- The `sizeof` operator.
- The ternary conditional operator.
- Compound assignment operators.
- Full support for standard library headers and a built-in C preprocessor.
- A separate intermediate representation and optimization levels.

### Research plans

With the language subset stable, I plan to focus on compiler optimization.

#### Phase 1 · Benchmarking

- [ ] Build a benchmark suite.
- [ ] Automate assembly instruction counts.
- [ ] Measure compilation time and program runtime.
- [ ] Compare correctness and performance with GCC.

#### Phase 2 · AST optimization

- [ ] Constant folding.
- [ ] Algebraic simplification.
- [ ] Simplification of branches with constant conditions.
- [ ] Unreachable statement elimination.
- [ ] AST comparisons before and after optimization.

#### Phase 3 · Intermediate representation and advanced optimization

- [ ] Three-address intermediate representation (IR).
- [ ] Basic blocks and control-flow graphs (CFG).
- [ ] Constant propagation.
- [ ] Common subexpression elimination (CSE).
- [ ] Dead code elimination (DCE).
- [ ] A framework for composing optimization passes.

Each optimization must preserve program semantics and observable behavior. I will measure its effects through reproducible experiments.

---

## 8. Origins and acknowledgments

I developed Sub_C while studying Warren Toomey’s open-source tutorial.

- Upstream project — [DoctorWkt/acwj](https://github.com/DoctorWkt/acwj)
- Tutorial — A Compiler Writing Journey
- License — [GNU General Public License v3.0](LICENSE)

The core design and main language mechanisms come from the tutorial. My work includes Chinese source annotations, project restructuring, the diagnostic system, language extensions, compiler inspection and automated testing.

I’m grateful to Warren Toomey for sharing the code and learning resources.
