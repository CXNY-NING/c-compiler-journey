# Sub_C 语言手册

[中文首页](../README.md) · [English](../README.en.md) · [如何构建和测试](TESTING.md)

本文针对 `ch37-baseline`。建议从下面这个程序开始。保存为 `my.c`，在仓库根目录构建后执行 `./build/cwj.exe -S -o my.s my.c && gcc my.s -o my && ./my`。预期输出一行 `120`。

```c
int factorial(int n) {
    if (n <= 1) { return 1; }
    return n * factorial(n - 1);
}

int main() {
    print factorial(5);
    return 0;
}
```

## 1. 文件与记号

源文件由文件作用域声明、类型定义和函数定义组成。把执行语句放进函数。要生成可运行程序，写 `int main()` 并在成功路径上 `return 0;`。标识符区分大小写，建议使用英文字母或下划线开头，后接字母、数字或下划线。支持 `//` 行注释和 `/* ... */` 块注释。

| 类别 | 保留字，共 20 个 |
| --- | --- |
| 标量类型 | `char int long void` |
| 类型声明 | `struct union enum typedef` |
| 条件与分支 | `if else switch case default` |
| 循环和跳转 | `while do for break continue return` |
| 输出 | `print` |

使用十进制整数字面量、单引号字符和双引号字符串。字符常量表示一个字节。可用 `\n`、`\t`、`\0`、`\\`、`\"`、`\'` 等转义。字符串包含内嵌零字节时，下标仍可读取其后的字节。见 [input22](../tests/cases/input22)。

## 2. 类型、作用域和声明

| 类型 | 当前约定 |
| --- | --- |
| char | 1 字节，按无符号字节读回 |
| int | 4 字节，按有符号整数读回 |
| long | 8 字节 |
| 指针 | 8 字节，偏移按目标元素大小缩放 |
| void | 用于无返回值函数和无参列表 |

全局对象可以在函数外声明。局部符号表按函数重建，避免依赖嵌套块同名遮蔽。声明可用逗号分隔，每个名字分别绑定星号与数组长度。普通对象声明后另写赋值语句，例如 `int total; total = 0;`。不要写 `int total = 0;`。使用前显式赋值。

## 3. 表达式和赋值

按从高到低的顺序阅读下表。同一级二元运算符左结合。括号可显式分组。

| 层 | 运算 |
| --- | --- |
| 后缀 | 调用、下标、成员 `.` 与 `->`、后缀 `++ --` |
| 前缀 | 取址 `&`、解引用 `*`、负号、`! ~ ++ --` |
| 乘除和取余 | `* / %` |
| 加减 | `+ -` |
| 移位 | `<< >>` |
| 大小比较 | `< <= > >=` |
| 相等比较 | `== !=` |
| 按位与 | `&` |
| 按位异或 | `^` |
| 按位或 | `&#124;` |
| 逻辑与 | `&&` |
| 逻辑或 | `&#124;&#124;` |

作为语句使用 `=`，左侧必须能写入。避免链式赋值和把赋值嵌入条件。前缀更新返回新值，后缀返回旧值。逻辑与、逻辑或会短路，参见 [input23](../tests/cases/input23)。不要依赖溢出、越界或无效指针的行为。

## 4. 条件、循环和跳转

条件使用整数或指针，零为假。对 if、else 和循环体统一写花括号。while 先判断，do-while 至少执行一次并在结尾写分号。for 在循环外声明变量，并填全初始化、条件和更新三部分。

```c
int main() {
    int i, sum;
    sum = 0;
    for (i = 1; i <= 5; i++) {
        if (i == 3) { continue; }
        sum = sum + i;
    }
    print sum;
    do { sum--; } while (sum > 10);
    print sum;
    return 0;
}
```

该程序先累加 1、2、4、5，打印 12，再减到 10。break 离开最近的循环或 switch。continue 回到最近的循环，for 会先做更新。

switch 的 case 写整数字面量或枚举常量，可写负整数。标签不得重复，至多一个 default。未写 break 会贯穿到下一分支。参见 [枚举分支](../examples/09_switch.c) 和 [嵌套跳转](../tests/cases/input30)。

## 5. 函数和输出

先定义再调用，或先写带分号的原型。可使用 `()` 或 `(void)` 表示无参。函数定义中为每个参数写出类型与名字。参数为整数或指针，最多 64 个。实参按从左到右求值。非 void 函数应在每条可达结束路径返回合适的值，void 函数可写 `return;`。

```c
int plus(int a, int b);

int main() {
    print plus(plus(1, 2), 4);
    return 0;
}

int plus(int a, int b) {
    return a + b;
}
```

上例打印 7。`print` 是项目的整数输出语句，每次追加换行。输出长整数或字符串时可声明外部函数 `int printf(char* format, ...);` 后调用，由 GCC 链接运行库，示例见 [input24](../tests/cases/input24)。可变参数原型用于调用外部函数，不提供完整标准库头文件兼容性。

## 6. 指针和数组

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

`&value` 获得地址，`*p` 读写该对象，因此输出 9。可以声明 `int a[4];`，下标从 0 到 3。只支持定长一维数组，长度 1～65536，总大小至多 16 MiB，元素类型必须完整。数组作为地址传入函数时另传长度。指针加一前进一个元素。见 [平方求和](../examples/06_arrays.c)。

## 7. 结构体、联合体、枚举与别名

在文件作用域定义复合类型和别名。结构体成员按布局分配，联合体成员共享起始地址。用点访问对象，用箭头访问指针，跨函数传复合对象时使用指针。枚举成员可以指定整数常量值。参见 [完整布局示例](../tests/cases/input25)。

```c
typedef int Score;
struct Pair { int first; int second; };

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

该程序从同一对象读出 11 和 31，输出 42。

## 8. 可选预处理

Linux 或 WSL 上可使用 GNU cpp。`-I` 后接搜索目录。行标记用于恢复文件和行号，列号按展开后的记号位置计算。

```bash
./build/cwj.exe --cpp -I tests/cases -S -o macros.s tests/cases/input27
gcc macros.s -o macros && ./macros
```

预期打印 18。预处理只展开宏和头文件，展开后的代码仍须属于本子集。

## 9. 主要语法摘录

下面的 EBNF 描述常用写法，省略复杂声明、类型合法性和错误恢复。`name` 表示标识符，`type` 表示已有类型，`expr` 按第 3 节解析，`lvalue` 表示可写对象。`simple` 可写赋值、自增自减或调用。

```ebnf
file       = { declaration | function | prototype | type_definition } ;
declaration = type, declarator, { ",", declarator }, ";" ;
declarator = { "*" }, name, [ "[", integer, "]" ] ;
prototype  = signature, ";" ;
function   = signature, block ;
signature  = type, { "*" }, name, "(", [ "void" | parameters ], ")" ;
parameters = parameter, { ",", parameter } ;
parameter  = type, { "*" }, name ;
block      = "{", { declaration | statement }, "}" ;
statement  = simple, ";" | "print", expr, ";" | "return", [ expr ], ";"
           | "if", "(", expr, ")", block, [ "else", block ]
           | "while", "(", expr, ")", block
           | "do", block, "while", "(", expr, ")", ";"
           | "for", "(", simple, ";", expr, ";", simple, ")", block
           | "break", ";" | "continue", ";" | selection ;
simple     = lvalue, "=", expr | update | call ;
selection  = "switch", "(", expr, ")", "{", { arm }, "}" ;
arm        = ( "case", constant | "default" ), ":", { statement } ;
```

## 10. 常见不兼容写法

- 不使用浮点类型、二维数组、普通对象初始化器、static、强制类型转换、sizeof、三目表达式或复合赋值。将 `x += 2;` 写成 `x = x + 2;`。
- 不在文件顶层写赋值、print 等执行语句。诊断示例见 [10_diagnostics.c](../examples/10_diagnostics.c)。
- 目标是 x86-64 System V ABI。当前编译器生成汇编，不能直接用它链接可执行文件。`-O0`、`-O1`、`-O2` 尚未提供。
