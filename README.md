# Sub_C

**简体中文** · [English](README.en.md)

[![CI](https://github.com/CXNY-NING/c-compiler-journey/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/CXNY-NING/c-compiler-journey/actions/workflows/ci.yml)
![C++14](https://img.shields.io/badge/C%2B%2B-14-00599C)
![Target](https://img.shields.io/badge/x86--64-GNU%20as-355E3B)
[![License](https://img.shields.io/badge/license-GPL--3.0-blue)](LICENSE)

Sub_C 是用 C++14 编写的教学型 C 子集编译器。输入一段程序，可以查看带位置的记号和抽象语法树，再读它生成的 x86-64 汇编。想从第一行代码开始，可以先运行下面的程序，再把 `42` 改成 `6 * 7`，观察树和汇编有什么变化。

[语言手册](docs/LANGUAGE.md) · [示例](examples/) · [测试指南](docs/TESTING.md) · [源码导读](docs/ARCHITECTURE.md) · [版本记录](CHANGELOG.md)

## 跑通第一个程序

推荐 x86-64 Ubuntu 或 WSL Ubuntu。需要 Git、Bash、g++、GCC 和 GNU 工具链，安装命令见[环境准备](docs/TESTING.md)。脚本会生成 `build/cwj.exe`，在 Linux 上它是本机构建的程序。

```bash
git clone https://github.com/CXNY-NING/c-compiler-journey.git
cd c-compiler-journey
./build.sh
./build/cwj.exe -S -o hello.s examples/01_hello.c
gcc hello.s -o hello
./hello
```

[01_hello.c](examples/01_hello.c) 的完整源码如下。运行结果为一行 `42`。`print` 是整数输出语句。

```c
int main() {
    print 42;
    return 0;
}
```

Sub_C 负责生成 `hello.s`。打开它，找到 `main`，可以看到常量装入寄存器及打印调用。GCC 负责汇编和链接。要试自己的程序，把上面的输入路径换成自己的 `.c` 文件即可。

## 第 37 章基线支持什么

| 能力 | 可以从哪里开始 |
| --- | --- |
| 整数、字符、字符串、运算符和短路求值 | [运算](examples/02_arithmetic.c)、[短路与副作用](tests/cases/input23) |
| 条件、三种循环、break、continue、switch 贯穿 | [循环](examples/03_control_flow.c)、[嵌套跳转](tests/cases/input30) |
| 函数原型、递归、寄存器和栈传参 | [递归](examples/05_recursion.c)、[八参数调用](tests/cases/input24) |
| 全局与局部对象、指针、一维数组 | [数组](examples/06_arrays.c)、[指针](examples/07_pointers.c) |
| struct、union、enum、typedef | [成员访问](examples/08_struct.c)、[复合类型](tests/cases/input25) |
| 可选 GNU cpp 预处理及头文件行号恢复 | [宏与头文件](tests/cases/input27) |

## 跟踪一次编译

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

前两个命令只打印中间结果。第三个故意触发错误，退出状态为 1。以下摘自实际输出。

```text
examples/10_diagnostics.c:第4行，第11列: error: 变量 'totl' 未声明 [E300]
      print totl;
            ^
examples/10_diagnostics.c:第4行，第11列: note: 是否想输入 'total'？
```

把变量名改回 `total` 后重新编译。错误码适合写自动化断言，行列和拼写建议可以直接用于修正程序。

## 教程来源与独立工作

基础词法、表达式解析、类型与汇编生成沿 [DoctorWkt/acwj](https://github.com/DoctorWkt/acwj) 的教学路线复现并整合。本版本覆盖至第 37 章的主要机制，保留上游来源和 [GPL-3.0 许可](LICENSE)。

| 在教程基础上完成的工作 | 给使用者带来的变化 |
| --- | --- |
| 设计带编号的中文诊断、期望记号集合、拼写建议和语法恢复 | 能从源行定位原因，一次发现多处问题 |
| 在本项目中独立扩展 do-while，完善带位置的记号和树转储 | 可以观察后测循环、优先级和语句结构 |
| 汇编先写临时流，源程序检查通过再写目标 | 编译源程序失败时保留上一次有效输出 |
| 整理 CMake、Visual Studio 和 Shell 构建，建设快照与运行回归 | 既能发现代码生成变化，也能验证产物能否正确运行 |

## 复现测试

在 x86-64 WSL Ubuntu、g++ 13.3.0 下，执行构建后运行以下命令。

```bash
./tests/run.sh
./tests/run_native.sh
./tests/run_demo.sh all
./examples/run_examples.sh
```

| 检查 | 结果 |
| --- | --- |
| 汇编、记号、诊断及驱动回归 | 106 通过，0 失败 |
| 重新编译、链接并执行 | 29 通过，0 失败 |
| 分组演示 | 7 组通过 |
| 教学示例 | 9 个程序输出一致，1 个预期错误通过 |

各组会复用输入，不能相加当作独立程序数。可用 `./tests/run_demo.sh 4` 单独查看复合类型演示。详见[测试指南](docs/TESTING.md)。

## 范围与下一步

`Sub_C/` 是编译器，`examples/` 面向初次使用者，`tests/` 存放回归输入和预期结果，`docs/` 提供技术说明。当前聚焦整数和指针，不支持浮点、sizeof、二维数组、三目运算符、普通对象声明时初始化和完整标准库头文件。

语言范围已经冻结。下一步先采集性能基准，再尝试 AST 优化和独立 IR。当前没有 Sub_C 的 `-O0`、`-O1` 或 `-O2` 开关，也没有优化收益数据。
