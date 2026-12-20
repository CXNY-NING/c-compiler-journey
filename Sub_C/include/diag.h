#ifndef DIAG
#define DIAG

#include <stdio.h>
#include <stdarg.h>

//诊断级别：致命 / 错误 / 警告 / 提示
typedef enum 
{
    DIAG_FATAL = 0,
    DIAG_ERROR,
    DIAG_WARNING,
    DIAG_NOTE
} DiagLevel;

//当前正在编译的源文件名，由 main 在编译开始前设置
extern const char *DIAG_current_file;
//是否出现过错误及以上的诊断，供后续「有错则不输出汇编」使用
extern int diag_had_error;
//恐慌恢复标志：解析出错后进入该状态，跳过记号直到同步点再继续
extern int diag_panic;

//一次编译最多报告的错误条数
#define DIAG_MAX_ERRORS 100

void diag_set_file(const char *fname);
//读入源码并按行缓存，供出错时打印原文
void diag_load_source(const char *fname);
//是否触及错误上限、被抑制的错误条数
extern int diag_error_limited;
extern int diag_suppressed_errors;

//核心报告函数：位置 + 级别 + 错误码 + 可变参数消息
void diag_report(int line, int col, DiagLevel level, int code,const char *fmt, ...);

//四级便捷宏
#define diag_fatal(l, c, code, ...)   diag_report((l), (c), DIAG_FATAL,  (code), __VA_ARGS__)
#define diag_error(l, c, code, ...)   diag_report((l), (c), DIAG_ERROR,  (code), __VA_ARGS__)
#define diag_warning(l, c, code, ...) diag_report((l), (c), DIAG_WARNING,(code), __VA_ARGS__)
#define diag_note(l, c, code, ...)    diag_report((l), (c), DIAG_NOTE,   (code), __VA_ARGS__)

//错误码常量表，按区间预留：E1xx 词法、E2xx 语法、E3xx 语义、W4xx 警告
#define E100_UNEXPECTED_CHAR 100   //词法：无法识别的字符
#define E101_NAME_TOO_LONG   101   //词法：标识符过长
#define E200_SYNTAX          200   //语法：通用语法错误
#define E201_EXPECTED_TOKEN  201   //语法：期望某记号
#define E202_USAGE           202   //命令行：用法错误
#define E300_UNDECLARED_ID   300   //语义：未声明的标识符
#define E301_DUPLICATE       301   //语义：同一作用域内重复定义
#define E302_CALL_ARITY      302   //语义：实参个数与形参不符
#define E303_RETURN_MISMATCH 303   //语义：return 与函数返回类型不符
#define E304_NOT_A_FUNC      304   //语义：标识符不是函数
#define E305_TOO_MANY_PARAMS 305   //语义：形参个数超出调用约定支持
#define E306_BAD_DEREF       306   //语义：解引用的操作数不是指针
#define E307_BAD_ADDR        307   //语义：取地址的操作数不是变量
#define E308_BAD_TYPE        308
#define E309_BAD_LVALUE      309
#define E310_BAD_CONTROL     310
#define W400_REDUNDANT       400   //警告：保留区间示例

#endif // !DIAG
