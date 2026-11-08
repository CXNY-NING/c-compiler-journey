#include "expect.h"
#include "diag.h"
#include <stdio.h>

#define TK_COUNT (void_op + 1)

//记号显示名，下标与 tokens 枚举一致
static const char* const kTokenNames[TK_COUNT] = {
	"文件结束", "+", "-", "*", "/",
	"==", "!=", ">", ">=", "<", "<=",
	"整数", "标识符",
	";", "print", "int", "=", "{", "}", "(", ")", "if", "else",
	"while", "for", "do", "void"
};

//诊断里按文法分组排序，不按枚举值
static const int kDisplayOrder[TK_COUNT] = {
	void_op, INT, INT_ident, I_value,
	print_op, if_op, else_op, while_op, for_op, do_op,
	add_op, sub_op, mul_op, div_op,
	equal_op, not_equal_op, great_then_op, great_then_or_equal_op,
	less_then_op, less_then_or_equal_op,
	L_big_bracket, R_big_bracket, L_bracket, R_bracket, Semicolon, assign_op,
	end
};

//文法按当前实现反推，不是完整 C
//  program  -> function+ 文件结束
//  function -> 'void' 标识符 '(' ')' 语句块
//  语句块   -> '{' 语句* '}'
//  语句     -> 'print' 表达式 ';' | 'int' 标识符 ';'
//            | 标识符 '=' 表达式 ';' | 'if' '(' 表达式 ')' 语句块
//            | 'while' '(' 表达式 ')' 语句块
//            | 'for' '(' 语句 ';' 表达式 ';' 语句 ')' 语句块
//            | 'do' 语句块 'while' '(' 表达式 ')' ';' | ';'
//  表达式   -> 初等项 (二元运算符 初等项)*
//  初等项   -> 整数 | 标识符
//括号表达式尚未实现，所以 FIRST(初等项) 不含 '('

//FIRST(function) 并上 FOLLOW(function)：顶层只接受 void 或文件结束
const unsigned int EXPECT_SET_FUNC_START =
	EXPECT_BIT(void_op) | EXPECT_BIT(end);

//FIRST(语句) 并上 FOLLOW(语句)：块内下一记号，含 '}' 与文件结束
const unsigned int EXPECT_SET_STMT_FIRST =
	EXPECT_BIT(print_op) | EXPECT_BIT(INT) | EXPECT_BIT(INT_ident) |
	EXPECT_BIT(if_op) | EXPECT_BIT(while_op) | EXPECT_BIT(for_op) | EXPECT_BIT(do_op) |
	EXPECT_BIT(Semicolon) | EXPECT_BIT(R_big_bracket) | EXPECT_BIT(end);

//FIRST(初等项)
const unsigned int EXPECT_SET_EXPR_FIRST =
	EXPECT_BIT(I_value) | EXPECT_BIT(INT_ident);

//FOLLOW(初等项)：可接续的二元运算符与表达式结束符
//语句起始关键字也能结束表达式，但由上层报缺失的分号，此处不列入
const unsigned int EXPECT_SET_EXPR_FOLLOW =
	EXPECT_BIT(add_op) | EXPECT_BIT(sub_op) | EXPECT_BIT(mul_op) | EXPECT_BIT(div_op) |
	EXPECT_BIT(equal_op) | EXPECT_BIT(not_equal_op) |
	EXPECT_BIT(great_then_op) | EXPECT_BIT(great_then_or_equal_op) |
	EXPECT_BIT(less_then_op) | EXPECT_BIT(less_then_or_equal_op) |
	EXPECT_BIT(Semicolon) | EXPECT_BIT(R_bracket) |
	EXPECT_BIT(R_big_bracket) | EXPECT_BIT(end);

//比较运算符集，供条件表达式检查使用
const unsigned int EXPECT_SET_COMPARISON =
	EXPECT_BIT(equal_op) | EXPECT_BIT(not_equal_op) |
	EXPECT_BIT(great_then_op) | EXPECT_BIT(great_then_or_equal_op) |
	EXPECT_BIT(less_then_op) | EXPECT_BIT(less_then_or_equal_op);

const char* token_display_name(int t)
{
	if (t >= 0 && t < TK_COUNT)
		return kTokenNames[t];
	return "未知记号";
}

int expect_set_contains(unsigned int set, int t)
{
	if (t < 0 || t >= TK_COUNT)
		return 0;
	return (set & EXPECT_BIT(t)) ? 1 : 0;
}

static char set_text_buf[1024];

const char* expect_set_text(unsigned int set)
{
	size_t used = 0;
	int first = 1;
	int t, i;
	set_text_buf[0] = '\0';
	for (i = 0; i < TK_COUNT; i++)
	{
		int n;
		t = kDisplayOrder[i];
		if (!expect_set_contains(set, t))
			continue;
		n = snprintf(set_text_buf + used, sizeof(set_text_buf) - used,
			"%s'%s'", first ? "" : "、", token_display_name(t));
		if (n < 0 || (size_t)n >= sizeof(set_text_buf) - used)
			break;
		used += (size_t)n;
		first = 0;
	}
	return set_text_buf;
}

void expect_error(int line, int col, unsigned int set, int actual, int actual_value)
{
	char actual_buf[64];
	int count = 0;
	int i;

	if (actual == I_value)
		snprintf(actual_buf, sizeof(actual_buf), "整数 %d", actual_value);
	else if (actual < 0)
	{
		if (actual_value > 0)
			snprintf(actual_buf, sizeof(actual_buf), "非法字符 '%c'", (char)actual_value);
		else
			snprintf(actual_buf, sizeof(actual_buf), "非法字符");
	}
	else
		snprintf(actual_buf, sizeof(actual_buf), "'%s'", token_display_name(actual));

	for (i = 0; i < TK_COUNT; i++)
		if (expect_set_contains(set, kDisplayOrder[i]))
			count++;

	if (count == 1)
		diag_report(line, col, DIAG_ERROR, E201_EXPECTED_TOKEN,
			"期望 %s，但遇到 %s", expect_set_text(set), actual_buf);
	else
		diag_report(line, col, DIAG_ERROR, E201_EXPECTED_TOKEN,
			"期望以下记号之一：%s，但遇到 %s", expect_set_text(set), actual_buf);
}
