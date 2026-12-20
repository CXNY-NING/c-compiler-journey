# 从源程序到 x86-64 汇编

[中文首页](../README.md) · [English](../README.en.md) · [语言手册](LANGUAGE.md)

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

## 读一棵树

在仓库根目录运行 `./build/cwj.exe --dump-ast examples/01_hello.c`。实际输出如下。

```text
func @1:1 type=0 id=0
  glue @3:5 type=0
    print_op @2:5 type=0
      I_value @2:11 type=4 value=42
    return @3:5 type=0
      I_value @3:12 type=4 value=0
```

`glue` 将两条语句按顺序连接。第 2 行第 11 列的整数节点保存 42，父节点决定把值送到整数打印例程。`type` 是内部编码，不能把它当作字节宽度。要看表达式如何影响结构，比较 [02_arithmetic.c](../examples/02_arithmetic.c) 中的两条 print。

## 按执行顺序阅读源码

| 入口 | 输入与产物 | 观察点 |
| --- | --- | --- |
| [main.cpp](../Sub_C/main.cpp) | 命令行、输入流、可选 GNU cpp | 转储和汇编走不同输出路径 |
| [scan.cpp](../Sub_C/scan.cpp) | 字符流 → 带行列的记号 | 字符串转义、注释和行标记 |
| [stmt.cpp](../Sub_C/stmt.cpp) | 顶层项、声明、语句 → AST | 函数原型、循环与分支目标 |
| [Parser.cpp](../Sub_C/Parser.cpp)、[Parser2.cpp](../Sub_C/Parser2.cpp) | 表达式 → 带类型的子树 | 前后缀、二元优先级和左结合 |
| [symbol.cpp](../Sub_C/symbol.cpp)、[types.cpp](../Sub_C/types.cpp) | 名称和声明 → 类型及存储位置 | 全局表、函数局部表、指针步长 |
| [ast.cpp](../Sub_C/ast.cpp) | 节点的创建、打印和释放 | 源位置、三个子指针、符号下标或常量 |
| [gen.cpp](../Sub_C/gen.cpp)、[cg.cpp](../Sub_C/cg.cpp) | 带类型树 → GNU 汇编 | 表达式临时寄存器、跳转标签和调用 |

语义检查与解析交织执行。驱动按顶层项取得根节点，在转储或生成后释放该树。当前没有独立 IR 管线。

## 从一次调用读懂栈帧

看 [input24](../tests/cases/input24) 中的八参数调用。整数或指针的前六个实参依次使用 %rdi、%rsi、%rdx、%rcx、%r8、%r9，剩余实参走栈。局部对象按 %rbp 相对偏移定位。调用点要保持 16 字节栈对齐，嵌套调用还需保护外层表达式的活跃临时值。可在生成汇编中定位 call，比较调用前的参数布置与返回后的栈恢复。

表达式生成使用有限的临时寄存器，分配和回收见 cg.cpp。char、int、long 与指针使用不同宽度的访存指令。数组下标和指针偏移按元素大小换算。不要假设任意深度的表达式都能成功分配寄存器。

## 诊断与输出保护

[expect.cpp](../Sub_C/expect.cpp) 根据解析位置组织期望记号，[diag.cpp](../Sub_C/diag.cpp) 输出分级错误和源码上下文。语法恢复在同步点继续，减少一次编译只能看到一个错误的情况。出现源程序错误时，驱动丢弃暂存的汇编。通过检查后才打开目标并复制内容，最终写入故障不提供原子替换保证。`./tests/run_demo.sh 7` 可验证失败时保留既有输出。

## 下一阶段

先固定程序、输入、编译命令和行为对照，采集指令数量与计时。计划在检查通过与汇编生成之间接入可关闭的 AST 优化，再研究 IR。任何变换都要保留短路、类型转换与调用副作用，例如 `0 * f()` 不能直接丢弃可能写入全局状态的调用。
