# Sub_C

**一个支持结构化错误诊断、编译过程观察与自动化验证的 C 语言子集编译器**

[![CI](https://github.com/CXNY-NING/c-compiler-journey/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/CXNY-NING/c-compiler-journey/actions/workflows/ci.yml)
![C++14](https://img.shields.io/badge/C%2B%2B-14-00599C)
![Target](https://img.shields.io/badge/x86--64-GNU%20as-355E3B)
[![License](https://img.shields.io/badge/license-GPL--3.0-blue)](LICENSE)

**简体中文** | [English](README.en.md)

[项目介绍](#一项目介绍) · [语言特性](#二支持的语言特性) · [自主创新与改进](#三自主创新与改进) · [测试成果](#五测试与验证) · [快速复现](#六快速复现)

## 一、项目介绍

Sub_C 是一个使用 C++14 编写的 C 语言子集编译器，能够将符合其语法规则的 C 源程序编译为 x86-64 汇编代码，并通过 GNU 工具链完成汇编、链接与运行。

本项目源于对编译原理的系统学习。在学习词法分析、语法分析、语义分析和目标代码生成等理论知识的过程中，我希望通过实际构建一个编译器，理解一段由程序员编写的高级语言代码，究竟是如何一步步转化为计算机可以执行的机器指令的。

为此，我选择了 Warren Toomey 的开源项目 [A Compiler Writing Journey（acwj）](https://github.com/DoctorWkt/acwj) 作为学习和实践的基础，跟随其教程逐步复现编译器的主要功能，并在此基础上进行自主扩展与工程化改造。

目前，项目已经完成至原教程第 37 章的主要功能集成，支持基本数据类型、指针、数组、函数调用、递归、结构体、联合体、枚举及多种控制流语句，具备从源代码分析到目标汇编生成的完整编译能力。

在基础编译器实现之外，我重点研究并改进了以下几个方面。

- **错误诊断与语法恢复。** 设计结构化错误诊断系统，实现源码位置追踪、错误上下文展示、标识符拼写建议、期望记号集合及多错误恢复。
- **编译过程可观测性。** 提供词法记号流和抽象语法树转储功能，使编译器内部的分析过程能够被直接观察。
- **语言功能自主扩展。** 独立扩展 do-while 循环等语言能力，完成从词法识别、语法分析到目标代码生成的完整实现。
- **编译器可靠性。** 引入编译输出保护机制，避免源程序编译失败时破坏已有的有效汇编文件。
- **工程化与自动化验证。** 建立多层次回归测试体系，支持从词法分析结果、汇编输出、错误诊断到实际程序运行结果的自动化验证。

随着编译器基础功能逐渐完善，项目现已冻结当前语言能力，后续将围绕编译优化、中间表示和性能评测开展进一步研究。

### 当前项目概况

| 项目 | 当前状态 |
|---|---|
| 实现语言 | C++14 |
| 输入语言 | C 语言子集及自主扩展 |
| 目标架构 | x86-64 |
| 目标代码 | GNU Assembly |
| 语法分析 | 手写递归下降与优先级爬升 |
| 调用约定 | System V AMD64 ABI |
| 支持关键字 | 20 个 |
| 常规回归测试 | 106 项通过 |
| 端到端运行测试 | 29 项通过 |
| 自动化持续集成 | GitHub Actions |
| 当前版本 | [ch37-baseline](https://github.com/CXNY-NING/c-compiler-journey/releases/tag/ch37-baseline) |

---

## 二、支持的语言特性

当前版本已经能够编译包含函数、递归、数组、指针、复合数据类型及复杂控制流的小型 C 子集程序。

### 2.1 基本语法

| 功能类别 | 支持内容 |
|---|---|
| 基本类型 | `char`、`int`、`long`、`void` |
| 变量声明 | 全局变量、局部变量、多变量声明 |
| 常量 | 整数常量、字符常量、字符串字面量 |
| 算术运算 | `+ - * / %` |
| 关系运算 | `== != > < >= <=` |
| 逻辑运算 | `&&`、`\|\|`、`!`、短路求值 |
| 位运算 | `&`、`\|`、`^`、`~`、`<<`、`>>` |
| 自增自减 | 前缀与后缀 `++`、`--` |
| 条件控制 | `if`、`else` |
| 循环控制 | `while`、`for`、`do-while` |
| 分支控制 | `switch`、`case`、`default` |
| 跳转控制 | `break`、`continue`、`return` |
| 函数 | 函数定义、原型声明、参数传递、递归、嵌套调用 |
| 指针 | 取址、解引用、指针运算、多级指针 |
| 数组 | 定长一维数组、下标访问 |
| 复合类型 | `struct`、`union`、`enum`、`typedef` |
| 输出 | 内置 `print`、外部 `printf` 调用 |
| 预处理 | 可选 GNU cpp、宏展开、头文件包含 |

### 2.2 函数与递归

以下程序使用递归计算整数阶乘。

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

运行结果

```text
120
```

该程序的编译涉及函数定义、参数传递、条件分支、递归调用、栈帧管理及返回值处理。

在 x86-64 平台上，编译器遵循 System V ABI，前六个整数或指针参数通过寄存器传递，其余参数通过栈传递，并在嵌套函数调用过程中维护临时值和栈对齐。

### 2.3 指针与内存访问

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

运行结果

```text
9
```

编译器根据变量类型决定内存访问宽度，并根据指针所指向的数据类型计算地址偏移。

| 数据类型 | 当前目标平台存储宽度 |
|---|---:|
| `char` | 1 byte |
| `int` | 4 bytes |
| `long` | 8 bytes |
| Pointer | 8 bytes |

### 2.4 结构体与类型别名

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

运行结果

```text
42
```

在处理复合类型时，编译器需要进行类型登记、成员布局、内存对齐及成员偏移计算。

### 2.5 复杂控制流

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

运行结果

```text
12
10
```

当前编译器支持循环嵌套、条件跳转、分支贯穿以及不同控制流结构之间的跳转目标管理。

更多语法规则、运算符优先级、代码示例及使用限制，请阅读以下资料。

- [Sub_C 语言使用手册](docs/LANGUAGE.md)
- [示例程序](examples/)

---

## 三、自主创新与改进

在跟随开源教程实现基础编译器的过程中，我逐渐发现，一个编译器除了需要正确地生成目标代码，还需要解决几个实际问题。

当用户编写的程序存在错误时，如何帮助他快速找到错误原因？当编译器生成了错误的汇编时，如何定位是哪个编译阶段出现了问题？当开发者修改了已有功能后，如何判断原有程序是否仍然能够正常运行？

围绕这些问题，我在原有开源编译器的基础上开展了以下自主设计与改进。

### 3.1 结构化错误诊断系统

在基础编译器的开发过程中，简单的错误提示往往只能说明程序出现了错误，用户仍然需要自行查找错误发生的位置与原因。

为改善这一问题，我设计了统一的错误诊断模块，在词法分析阶段记录记号对应的源码位置，并将这些信息传递至后续语法分析和语义检查阶段。

例如，用户输入以下程序。

```c
int main() {
    int total;
    total = 42;
    print totl;
    return 0;
}
```

其中，变量 `total` 被错误地拼写为 `totl`。编译器实际输出节选如下。

```text
examples/10_diagnostics.c:第4行，第11列: error: 变量 'totl' 未声明 [E300]
      print totl;
            ^
examples/10_diagnostics.c:第4行，第11列: note: 是否想输入 'total'？
```

通过这一机制，用户能够直接获得错误所在的文件、行号、列号、错误类型、相关源码和可能的修改建议。

#### 主要实现

- 统一的诊断报告接口。
- Fatal、Error、Warning、Note 四级诊断体系。
- 基于错误码的分类管理。
- 源码上下文回显与错误位置指示。
- 基于符号表的标识符拼写建议。
- 错误数量统计与上限控制。

[diag.cpp](Sub_C/diag.cpp) · [symbol.cpp](Sub_C/symbol.cpp)

### 3.2 基于 FIRST / FOLLOW 集的语法提示与错误恢复

在语法分析过程中，当实际读取的记号与当前语法规则不匹配时，编译器需要判断当前位置本应出现哪些内容。

本项目将编译原理中的 FIRST 集、FOLLOW 集思想应用于实际的递归下降分析器，通过维护不同语法位置对应的期望记号集合，为用户提供更具体的语法错误提示。

同时，引入恐慌模式恢复机制（Panic Mode Recovery）。

```mermaid
flowchart TD
    A[读取当前记号] --> B{是否符合语法规则}
    B -->|是| C[继续语法分析]
    B -->|否| D[获取期望记号集合]
    D --> E[生成错误诊断]
    E --> F[寻找适当的同步位置]
    F --> G{是否可以继续解析}
    G -->|是| A
    G -->|否| H[结束解析并报告错误]
```

发生语法错误后，编译器会根据当前解析位置寻找合适的同步记号，例如分号和花括号，并尝试恢复后续分析。

该机制支持以下行为。

- 在一次编译中报告多个错误。
- 减少部分语法错误引起的级联报错。
- 根据当前语法位置提供期望记号。
- 达到错误数量上限后停止继续报告。
- 存在编译错误时阻止无效汇编输出。

[expect.cpp](Sub_C/expect.cpp) · [stmt.cpp](Sub_C/stmt.cpp)

### 3.3 编译过程可观测性

为了在学习编译原理时看清编译器内部的工作过程，也方便在开发时定位问题，我增加了编译中间结果的转储功能。

以如下程序为例。

```c
int main() {
    print 42;
    return 0;
}
```

#### 观察词法分析结果

```bash
./build/cwj.exe --dump-tokens examples/01_hello.c
```

实际输出节选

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

#### 观察抽象语法树

```bash
./build/cwj.exe --dump-ast examples/01_hello.c
```

实际输出

```text
func @1:1 type=0 id=0
  glue @3:5 type=0
    print_op @2:5 type=0
      I_value @2:11 type=4 value=42
    return @3:5 type=0
      I_value @3:12 type=4 value=0
```

对应的树形结构可以表示为下图。

```mermaid
flowchart TD
    A[Function main] --> B[Glue]
    B --> C[Print]
    B --> D[Return]
    C --> E[Integer 42]
    D --> F[Integer 0]
```

借助这些功能，开发者可以分别检查不同编译阶段的中间结果。

| 观察对象 | 可以定位的问题 |
|---|---|
| Token | 关键字识别、数字解析、运算符识别 |
| AST | 运算符优先级、表达式结合性、控制流结构 |
| 汇编 | 指令选择、地址计算、寄存器使用 |
| 运行结果 | 程序实际执行行为 |

这些中间结果也为后续开发编译优化器、比较优化前后的程序结构提供了基础。

### 3.4 自主语言扩展——do-while

在基础教程实现之上，我独立增加了 do-while 循环支持。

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

预期输出

```text
0
1
2
```

与普通 while 循环相比，do-while 要求先执行循环体，再判断循环条件。

```mermaid
flowchart LR
    subgraph While
        A[判断条件] -->|成立| B[执行循环体]
        B --> A
        A -->|不成立| C[结束]
    end

    subgraph DoWhile
        D[执行循环体] --> E[判断条件]
        E -->|成立| D
        E -->|不成立| F[结束]
    end
```

这项扩展涉及编译器多个阶段的协同修改。

| 编译阶段 | 实现内容 |
|---|---|
| 词法分析 | 增加 do 关键字识别 |
| 语法分析 | 增加 do-while 语句解析 |
| AST 构建 | 增加对应循环节点 |
| 代码生成 | 实现后测循环的跳转逻辑 |
| 控制流处理 | 处理 break 与 continue |
| 回归测试 | 验证循环执行次数及退出行为 |

通过这一过程，我完整地走了一遍新语言特性如何从语法规则落实到最终的目标代码。

### 3.5 编译输出保护机制

如果编译器在打开目标文件时直接清空原有内容，那么后续一旦出现语法或语义错误，用户上一次正确生成的汇编文件也可能遭到破坏。

为解决这一问题，本项目引入了临时输出机制。

```mermaid
flowchart TD
    A[开始编译] --> B[创建临时输出流]
    B --> C[生成汇编代码]
    C --> D{是否存在编译错误}
    D -->|是| E[丢弃临时内容]
    E --> F[保留原有目标文件]
    D -->|否| G[写入正式目标文件]
    G --> H[编译成功]
```

编译过程中生成的汇编首先写入临时文件。当源程序通过检查后，再写入正式目标文件。

该机制能够避免源程序错误覆盖已有的有效编译结果。最终目标文件写入阶段发生的磁盘故障仍不具备完整的原子替换保证。

### 3.6 自动化回归测试体系

编译器的不同模块之间存在较强的关联性。例如，一次针对类型系统的修改，可能同时影响指针运算、函数传参、寄存器使用以及最终生成的汇编。

为降低功能迭代过程中引入回归错误的风险，我建立了覆盖多个编译阶段的自动化测试体系。

```mermaid
flowchart TD
    A[测试程序] --> B[Sub_C 编译器]
    B --> C[词法分析结果]
    B --> D[目标汇编]
    B --> E[错误诊断]
    D --> F[汇编与链接]
    F --> G[实际运行]
    C --> H[Token 快照验证]
    D --> I[汇编快照验证]
    E --> J[诊断基线验证]
    G --> K[运行结果验证]
    H --> L[自动化测试结果]
    I --> L
    J --> L
    K --> L
```

其中，汇编快照用于观察生成代码是否发生变化，端到端运行测试用于判断目标程序的实际执行结果是否符合预期。

两种验证方式相互补充，也为后续开展编译优化研究提供了可靠的正确性对照。

---

## 四、编译器整体架构

Sub_C 采用手写词法分析器、递归下降语法分析器及基于 AST 的目标代码生成方式。

当前编译流程如下。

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

### 核心模块

| 模块 | 源文件 | 主要职责 |
|---|---|---|
| 编译驱动 | [main.cpp](Sub_C/main.cpp) | 参数解析、输入输出与编译流程控制 |
| 词法分析 | [scan.cpp](Sub_C/scan.cpp) | 字符流读取、记号识别及位置追踪 |
| 表达式解析 | `Parser*.cpp` | 运算符优先级、表达式分析 |
| 语句分析 | [stmt.cpp](Sub_C/stmt.cpp) | 函数、声明、控制流分析 |
| 抽象语法树 | [ast.cpp](Sub_C/ast.cpp) | AST 创建、转储与释放 |
| 类型系统 | [types.cpp](Sub_C/types.cpp) | 类型检查、类型转换 |
| 符号管理 | [symbol.cpp](Sub_C/symbol.cpp) | 全局及局部符号、栈偏移管理 |
| 代码生成 | [gen.cpp](Sub_C/gen.cpp) | AST 遍历与目标代码生成 |
| 汇编后端 | [cg.cpp](Sub_C/cg.cpp) | 指令生成、寄存器及栈帧管理 |
| 错误诊断 | [diag.cpp](Sub_C/diag.cpp) | 错误报告、源码上下文与位置指示 |
| 期望集合 | [expect.cpp](Sub_C/expect.cpp) | 语法期望记号管理 |

建议对源码感兴趣的读者从 `main.cpp` 开始，选择一个简单的输入程序，按照实际调用顺序跟踪完整的编译过程。

详细说明见[编译器架构与源码阅读指南](docs/ARCHITECTURE.md)。

---

## 五、测试与验证

当前版本已在独立检出的 Linux 环境下完成重新构建和自动化测试，并通过 GitHub Actions 持续集成验证。

### 5.1 测试环境

| 环境 | 配置 |
|---|---|
| 操作系统 | Ubuntu / WSL |
| 宿主架构 | x86-64 |
| 构建工具 | GCC / G++ 13.3.0 |
| 实现标准 | C++14 |
| 汇编工具链 | GNU as / GCC |

### 5.2 测试结果

| 测试类别 | 通过 | 失败 | 状态 |
|---|---:|---:|---|
| 常规回归测试 | 106 | 0 | ✅ PASS |
| 端到端运行测试 | 29 | 0 | ✅ PASS |
| 综合功能演示 | 7 | 0 | ✅ PASS |
| 示例程序 | 10 | 0 | ✅ PASS |

各类测试之间存在样例复用，分别统计其验证结果。10 个示例包括 9 个正常程序和 1 个预期报错的程序。七组演示在本地验证。

[查看 GitHub Actions 实际运行记录](https://github.com/CXNY-NING/c-compiler-journey/actions/runs/50599170834)

### 5.3 代表性测试用例

| 测试用例 | 验证内容 |
|---|---|
| [input14](tests/cases/input14) | 递归函数与返回值 |
| [input22](tests/cases/input22) | 指针、数组、字符与长整数 |
| [input23](tests/cases/input23) | 短路求值及自增运算 |
| [input24](tests/cases/input24) | 八参数传递与嵌套函数调用 |
| [input25](tests/cases/input25) | 结构体、联合体与类型别名 |
| [input27](tests/cases/input27) | 宏展开与头文件处理 |
| [input30](tests/cases/input30) | switch 与循环嵌套跳转 |

---

## 六、快速复现

### 6.1 准备环境

推荐使用 x86-64 Ubuntu 或 WSL Ubuntu。

```bash
sudo apt update
sudo apt install git bash build-essential cpp coreutils diffutils
```

### 6.2 克隆项目

```bash
git clone https://github.com/CXNY-NING/c-compiler-journey.git
cd c-compiler-journey
```

如果需要复现本文对应的冻结版本，请切换至以下标签。

```bash
git switch --detach ch37-baseline
```

### 6.3 构建编译器

```bash
./build.sh
```

构建成功后将生成以下可执行文件。

```text
build/cwj.exe
```

### 6.4 编译并运行第一个程序

```bash
./build/cwj.exe -S -o hello.s examples/01_hello.c
gcc hello.s -o hello
./hello
```

预期输出

```text
42
```

### 6.5 编写自己的程序

创建文件 `my_program.c`。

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

使用 Sub_C 编译。

```bash
./build/cwj.exe -S -o my_program.s my_program.c
```

使用 GCC 汇编并链接。

```bash
gcc my_program.s -o my_program
```

执行程序。

```bash
./my_program
```

预期输出

```text
5050
```

你还可以直接观察自己编写的程序在编译器内部的表示。

```bash
# 查看词法记号
./build/cwj.exe --dump-tokens my_program.c

# 查看抽象语法树
./build/cwj.exe --dump-ast my_program.c

# 查看生成的汇编
cat my_program.s
```

### 6.6 运行全部自动化测试

```bash
# 常规回归测试
./tests/run.sh

# 端到端运行测试
./tests/run_native.sh

# 七组功能演示
./tests/run_demo.sh all

# 示例程序验证
./examples/run_examples.sh
```

### 6.7 命令行参数

| 参数 | 功能 |
|---|---|
| `-h`、`--help` | 查看帮助 |
| `-o <file>` | 指定汇编输出文件 |
| `-S` | 显式选择汇编输出 |
| `--dump-tokens` | 输出词法分析结果 |
| `--dump-ast`、`-T` | 输出抽象语法树 |
| `--cpp` | 启用 GNU cpp 预处理 |
| `-I <directory>` | 指定头文件搜索目录 |

完整的测试方法及自行添加测试用例的步骤见[测试与复现指南](docs/TESTING.md)。

---

## 七、当前限制与后续计划

Sub_C 是我在前人开源成果的基础上，为学习和实践编译原理而开发的个人项目。目前实现的是 C 语言的一个子集，尚未覆盖完整的 C 语言标准。

目前不支持的主要功能包括以下几项。

- 浮点数据类型。
- 普通变量声明时初始化。
- 多维数组。
- 显式强制类型转换。
- `sizeof` 运算符。
- 三目运算符。
- 复合赋值运算符。
- 完整的标准库头文件及 C 预处理器。
- 独立中间表示与优化等级。

### 后续研究方向

随着基础语言功能逐渐稳定，项目将从语言功能扩展阶段进入编译优化研究阶段。

#### Phase 1 · 性能基准建设

- [ ] 建立标准基准测试程序集。
- [ ] 自动统计生成的汇编指令数量。
- [ ] 采集编译耗时及目标程序运行时间。
- [ ] 建立与 GCC 的正确性及性能对照。

#### Phase 2 · AST 优化

- [ ] 常量折叠（Constant Folding）。
- [ ] 代数化简（Algebraic Simplification）。
- [ ] 常量条件分支化简。
- [ ] 不可达语句消除。
- [ ] 优化前后 AST 对照。

#### Phase 3 · 中间表示与进阶优化

- [ ] 三地址码中间表示（IR）。
- [ ] 基本块与控制流图（CFG）。
- [ ] 常量传播（Constant Propagation）。
- [ ] 公共子表达式消除（CSE）。
- [ ] 死代码消除（DCE）。
- [ ] 可组合的优化 Pass 管理机制。

后续优化工作的首要约束是保证程序语义与可观察行为的一致性，并通过可复现的实验数据评估优化效果。

---

## 八、项目来源与致谢

本项目基于 Warren Toomey 的开源教程进行学习与实践。

- 原始项目：[DoctorWkt/acwj](https://github.com/DoctorWkt/acwj)
- 教程名称：A Compiler Writing Journey
- 开源协议：[GNU General Public License v3.0](LICENSE)

编译器的基础设计与主要语言机制来源于原教程。项目在此基础上进行了中文注释整理、工程结构改造、错误诊断系统设计、语言功能扩展、编译过程观察及自动化测试体系建设。

感谢原作者提供的开源代码与学习资料。
