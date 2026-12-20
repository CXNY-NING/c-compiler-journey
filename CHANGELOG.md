# Release notes

## ch37-baseline · 第 37 章语言基线

[中文介绍](README.md) · [English overview](README.en.md)

- 编译器整合全局对象、指针与定长一维数组、带类型函数调用、结构体与联合体、枚举和别名，支持可选 GNU cpp 与 switch 控制流。
- 增加带位置的树转储、源程序报错时的输出保护，以及对栈上传参、头文件诊断和嵌套跳转的回归验证。
- 提供十个可执行检查的教学示例、语言手册和独立的 Linux 测试流程。

This release integrates the main tutorial features through chapter 37. It adds typed calls, aggregate layout, optional preprocessing, switch control flow, source-located inspection and output protection. See [testing](docs/TESTING.md) for reproducible results. The next phase starts with measurement. No optimization level is included.
