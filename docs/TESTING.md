# 构建、测试与复现

[中文首页](../README.md) · [English](../README.en.md) · [语法规则](LANGUAGE.md)

## 从空目录开始

在 x86-64 Ubuntu 或 WSL Ubuntu 中执行。已装齐工具时跳过安装命令。Linux 上的 build/cwj.exe 是本机构建的可执行文件。

```bash
sudo apt update
sudo apt install git bash build-essential cpp coreutils diffutils
git clone https://github.com/CXNY-NING/c-compiler-journey.git
cd c-compiler-journey
git switch --detach ch37-baseline
./build.sh
./tests/run.sh
./tests/run_native.sh
./tests/run_demo.sh all
./examples/run_examples.sh
```

在仓库根目录逐条运行，检查每一步退出状态。要练习修改代码，可先从标签创建个人开发分支。当前 CI 对 main 的推送和拉取请求运行构建、常规回归、端到端测试和教学示例，七组演示可在本地单独复现。

## 如何读结果

| 命令 | 参考结果 | 验证范围 |
| --- | --- | --- |
| `./tests/run.sh` | 106 通过、0 失败 | 汇编和记号快照、错误信息、恢复与驱动行为 |
| `./tests/run_native.sh` | 29 通过、0 失败 | 本次编译出的汇编经 GCC 链接，再运行并比对输出和退出状态 |
| `./tests/run_demo.sh all` | 7 组通过 | 展示源码案例、输出、预期错误和输出保护 |
| `./examples/run_examples.sh` | 10 项通过 | 9 个成功程序和 1 个故意失败的诊断样例 |

参考环境为 WSL Ubuntu、g++ 13.3.0、x86-64。各组共享部分样本。看到 SKIP 时应检查工具链和期望文件。示例 10 的错误是预期行为，最后应有 `PASS 10_diagnostics`。没有可执行输出只表示编译环节被拒绝，不能当作运行验证。

## 运行自己的程序

先复制可工作的递归示例，改变 `factorial(5)` 的参数后重新运行。保留 5 时应打印 120，改成 6 时应打印 720。

```bash
cp examples/05_recursion.c my.c
./build/cwj.exe --dump-tokens my.c
./build/cwj.exe --dump-ast my.c
./build/cwj.exe -S -o my.s my.c && gcc my.s -o my && ./my
```

先检查 Sub_C 的源文件位置和错误码。若 GCC 链接失败，检查是否提供 main、外部函数定义和兼容的目标平台。若执行输出不符，核对 AST 中的运算次序、类型和调用，再对照生成的汇编。用 `&&` 连接各阶段可避免误执行上一次留下的产物。

## 十个教学示例

| 文件 | 预期输出或诊断 |
| --- | --- |
| [01_hello](../examples/01_hello.c) | 42 |
| [02_arithmetic](../examples/02_arithmetic.c) | 45、60 |
| [03_control_flow](../examples/03_control_flow.c) | 12、10 |
| [04_functions](../examples/04_functions.c) | 7 |
| [05_recursion](../examples/05_recursion.c) | 120 |
| [06_arrays](../examples/06_arrays.c) | 14 |
| [07_pointers](../examples/07_pointers.c) | 9 |
| [08_struct](../examples/08_struct.c) | 42 |
| [09_switch](../examples/09_switch.c) | 1 |
| [10_diagnostics](../examples/10_diagnostics.c) | E300、退出 1、无新汇编 |

## 七组演示与新增回归

`./tests/run_demo.sh 1` 到 `./tests/run_demo.sh 7` 依次演示数组与指针、字面量和运算、函数传参、复合类型、预处理、循环与 switch、AST 和输出保护。用 `./tests/run_demo.sh --report 4` 只查看源码和预期结果，不会执行程序。

1. 从未占用的编号开始，例如 `tests/cases/input31`。文件名不带 .c。可选 `input31.options` 每行放一个参数，预处理可参考 input27。
2. 先独立确定预期行为。在 `tests/native/expected/input31.out` 写入准确输出，包括换行。若需要外部实现，可加 `tests/native/input31.c` 由 GCC 一起链接。
3. 编译到临时位置并检查汇编，审查通过后将其放到 `tests/expected/input31.s`。同样检查 `--dump-tokens` 的结果并保存到 `tests/dump/expected/input31.tokens`。不要自动接受所有新快照。
4. 错误样例添加到 `tests/diag/cases/`，对应的 `.err` 放到 `tests/diag/expected/`。沿用现有驱动的相对路径，核对诊断位置、错误码、退出状态以及是否留下意外输出。
5. 重跑两个回归脚本，确认新增样例出现在 PASS 输出中。已有期望出现变化时先解释原因，尤其要注意诊断列号、记号末尾空字段与换行。
