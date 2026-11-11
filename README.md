# c-compiler-journey

一个用于系统学习编译原理的手写 C 语言子集编译器：词法分析 → 语法分析 → 语义分析 → x86-64 汇编生成。

> **关于原创性（重要）**
> 本项目的核心实现跟随开源教程 [DoctorWkt/acwj](https://github.com/DoctorWkt/acwj) 逐章复现，
> 基础编译器逻辑的版权归原作者所有。本人在此之上的产出为：中文注释、工程化改造（目录重构、
> 编码统一、跨工具链构建、回归测试）、缺陷修复与自主语言扩展。**这不是从零原创的编译器设计。**

## 当前进度

| 项目 | 状态 |
|---|---|
| 教程章节 | 第 01 ~ 11 章 |
| 代码规模 | 约 2800 行 C++（源文件 2428 行、头文件 349 行） |
| 输出目标 | x86-64 GNU as 汇编（`.s`） |
| 语言特性 | 表达式与运算符优先级、变量、赋值、`if/else`、`while`、`for`、`do-while`、函数定义与调用 |
| 自主扩展 | `do-while` 语句、诊断系统、命令行接口 |
| 诊断能力 | 行列定位（列号按 UTF-8 字符数）、四级诊断与 E1xx/E2xx/E3xx/W4xx 错误码、源码上下文与 `^` 指示、拼写建议、FIRST/FOLLOW 期望记号集合、多错误报告与语句级恐慌恢复、有错不产出汇编 |
| 命令行 | `-o <文件>` 指定汇编输出（默认 `out.s`）、`-h` / `--help` |
| 工程化 | 单库目录结构、UTF-8 源码统一、GCC/Clang/MSVC 三工具链构建、汇编快照与诊断输出双层回归测试 |

## 目录结构

```
Sub_C/              主工作库：日常改代码全在这里
  include/          头文件
  *.cpp             源文件
  Sub_C.sln         Visual Studio 解决方案
tests/
  cases/            汇编快照用例输入
  expected/         golden 快照（期望汇编）
  diag/             诊断回归用例与基线
  run.sh            回归测试脚本
build.sh            命令行构建（MinGW / GCC / Clang）
CMakeLists.txt      跨平台构建（CMake / CI / VS「打开文件夹」）
```

历史章节快照未包含在本仓库中，仅在本地归档。

## 构建

```bash
./build.sh          # 编译编译器 → build/cwj.exe
./tests/run.sh      # 跑回归测试
```

使用 Visual Studio：打开 `Sub_C/Sub_C.sln`，工具栏选 `x64` + `Debug`，按 F5。

使用 CMake：

```bash
cmake -S . -B build-cmake && cmake --build build-cmake
```

## 命令行用法

```bash
./build/cwj.exe [-o 输出文件] 输入文件
./build/cwj.exe --help
```

默认的汇编输出文件是当前工作目录下的 `out.s`，可用 `-o` 改写。
源文件出错时诊断写到 stderr，包含文件名、行列、错误码、源码行与指示位置；有错误则不生成 `.s`，进程以非 0 退出。

## 运行生成的程序

编译器产出的是 x86-64 汇编，需要在 Linux 上汇编并运行：

```bash
gcc -o out out.s && ./out
```

## 回归测试

`tests/run.sh` 比对两类基线：

| 基线 | 内容 | 比对方式 |
|---|---|---|
| `tests/expected/*.s` | 正确程序的汇编输出 | 文本逐字节比对 |
| `tests/diag/expected/*.err` | 错误程序的诊断输出 | 原始字节比对（`cmp -s`） |

诊断基线是 GBK 诊断字符串与 UTF-8 源码原文的混合编码，不要转码或修改行尾；
`^` 按终端显示宽度对齐（Tab 展开到 8 列边界、东亚宽字符算 2 列），诊断行里的列号仍按 UTF-8 字符数统计。
脚本另含 7 条期望集合断言（AC-04）。当前共 24 项，全部通过。

新增语言特性或改动诊断措辞后，确认差异符合预期，再用新输出更新对应基线。

## 许可

GPL-3.0，与上游教程保持一致，详见 [LICENSE](LICENSE)。

上游项目：<https://github.com/DoctorWkt/acwj>
