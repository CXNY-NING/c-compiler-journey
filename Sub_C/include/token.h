#include<stdio.h>
#include<string.h>

#ifndef Token
#define Token
//暂时仅支持标识符 + - * / int值(0~9组成的数字) ; print int = 
//token 的定义
typedef struct token
{
	int token;//确定是哪一种表示符
	long long int_value;//若是数字，则记录下值；64 位以容纳 long 字面量
	int line;//所在行
	int col;//所在列，按字符数计
}token;

//对现有的标识符编号 
// 结束符 end
// 运算符号 + - * / 
// 逻辑运算符 == != > >= < <=
// 值 int常量，int变量
// 标识符 ; print int 赋值符号 { } ( ) if else while for
enum tokens
{
	end,
	add_op, sub_op, mul_op, div_op,
	equal_op, not_equal_op, great_then_op, great_then_or_equal_op, less_then_op, less_then_or_equal_op,
	I_value, INT_ident,
	Semicolon, print_op, INT, CHAR, LONG, assign_op, L_big_bracket, R_big_bracket, L_bracket, R_bracket, if_op, else_op,
	while_op, for_op, do_op, void_op, RETURN, COMMA, AMPER, L_square, R_square, CHAR_literal, STRING_literal,
	bit_or, bit_xor, shift_left, shift_right, log_or, log_and, invert_op, log_not,
	inc_op, dec_op, remainder_op, dot_op, ellipsis, arrow_op, STRUCT, UNION, ENUM, TYPEDEF, BREAK, CONTINUE, SWITCH, CASE, DEFAULT, COLON, TOKEN_COUNT
};

//变量的基本类型，宽度与 C 在 x86-64 上一致
//char 1 字节、int 4 字节、long 8 字节
//P_VOID 只用于函数返回类型，P_NONE 用于函数名等非变量符号
enum types
{
	P_NONE = 0,
	P_VOID,
	P_CHAR,
	P_INT,
	P_LONG,
	P_FIRST_RECORD
};

//类型编码：低 8 位是基类型，高 8 位是指针层级
//0x102 表示 int *，0x202 表示 int **，指针本身一律占 8 字节
#define T_BASE(t)   ((t) & 0xFF)
#define T_LEVEL(t)  ((t) >> 8)
#define T_IS_PTR(t) (T_LEVEL(t) > 0)
#define T_PTR(t)    ((t) + 0x100)
#define T_DEREF(t)  ((t) - 0x100)

//函数声明和调用的容量限制；参数位置由 System V ABI 决定
#define CALL_MAX_ARGS 64

//64 位整数的 printf 格式
//MinGW 的 msvcrt 认 I64d，用 lld 时 gcc 会误报格式警告；其余平台用 lld
#if defined(__MINGW32__)
#define CWJ_I64 "I64d"
#else
#define CWJ_I64 "lld"
#endif

extern const char* tokens_type[];

#endif // !Token
