#include "expect.h"
#include "diag.h"
#include <stdio.h>

static_assert(TOKEN_COUNT <= 128, "expectation set is too small");
#define TK_COUNT TOKEN_COUNT

//记号显示名，下标与 tokens 枚举一致
static const char* const kTokenNames[TK_COUNT] = {
	"文件结束", "+", "-", "*", "/",
	"==", "!=", ">", ">=", "<", "<=",
	"整数", "标识符",
	";", "print", "int", "char", "long", "=", "{", "}", "(", ")", "if", "else",
	"while", "for", "do", "void", "return", ",", "&", "[", "]", "字符常量", "字符串", "|", "^", "<<", ">>", "||", "&&", "~", "!", "++", "--", "%", ".", "...", "->", "struct", "union", "enum", "typedef", "break", "continue", "switch", "case", "default", ":"
};

//诊断里按文法分组排序，不按枚举值
static const int kDisplayOrder[TK_COUNT] = {
	void_op, INT, CHAR, LONG, INT_ident, I_value, CHAR_literal, STRING_literal,
	print_op, if_op, else_op, while_op, for_op, do_op, RETURN,
	add_op, sub_op, mul_op, div_op,
	equal_op, not_equal_op, great_then_op, great_then_or_equal_op,
	less_then_op, less_then_or_equal_op,
	L_big_bracket, R_big_bracket, L_bracket, R_bracket, Semicolon, COMMA, assign_op, AMPER, L_square, R_square,
	bit_or, bit_xor, shift_left, shift_right, log_or, log_and, invert_op, log_not, inc_op, dec_op, remainder_op, dot_op, ellipsis, arrow_op, STRUCT, UNION, ENUM, TYPEDEF, BREAK, CONTINUE, SWITCH, CASE, DEFAULT, COLON,
	end
};

//文法按当前实现反推
//  program  -> function+ 文件结束
//  function -> ('void'|'int'|'char'|'long') 标识符 '(' 形参表? ')' 语句块
//  形参表   -> 形参 (',' 形参)*
//  形参     -> ('int'|'char'|'long') 标识符
//  语句块   -> '{' 语句* '}'
//  语句     -> 'print' 表达式 ';' | ('int'|'char'|'long') 标识符 ';'
//            | 标识符 '=' 表达式 ';' | 标识符 '(' 实参表? ')' ';'
//            | 'return' 表达式? ';'
//            | 'if' '(' 表达式 ')' 语句块 ('else' 语句块)?
//            | 'while' '(' 表达式 ')' 语句块
//            | 'for' '(' 语句 ';' 表达式 ';' 语句 ')' 语句块
//            | 'do' 语句块 'while' '(' 表达式 ')' ';' | ';'
//  表达式   -> 前缀表达式 (二元运算符 前缀表达式)*
//  前缀表达式 -> 初等项 | '*' 前缀表达式 | '&' 前缀表达式
//  初等项   -> 整数 | 标识符 | 标识符 '(' 实参表? ')'
//括号表达式尚未实现，所以 FIRST(初等项) 不含 '('

//FIRST(function) 并上 FOLLOW(function)：顶层只接受四种返回类型或文件结束
const ExpectSet EXPECT_SET_FUNC_START =
	EXPECT_BIT(void_op) | EXPECT_BIT(INT) | EXPECT_BIT(CHAR) | EXPECT_BIT(LONG) |
	EXPECT_BIT(STRUCT) | EXPECT_BIT(UNION) | EXPECT_BIT(ENUM) | EXPECT_BIT(TYPEDEF) | EXPECT_BIT(end);

//FIRST(语句) 并上 FOLLOW(语句)：块内下一记号，含 '}' 与文件结束
const ExpectSet EXPECT_SET_STMT_FIRST =
	EXPECT_BIT(print_op) | EXPECT_BIT(INT) | EXPECT_BIT(CHAR) | EXPECT_BIT(LONG) | EXPECT_BIT(INT_ident) |
	EXPECT_BIT(if_op) | EXPECT_BIT(while_op) | EXPECT_BIT(for_op) | EXPECT_BIT(do_op) |
	EXPECT_BIT(RETURN) | EXPECT_BIT(Semicolon) | EXPECT_BIT(R_big_bracket) | EXPECT_BIT(end) |
	EXPECT_BIT(STRUCT) | EXPECT_BIT(UNION) | EXPECT_BIT(ENUM) | EXPECT_BIT(mul_op) |
	EXPECT_BIT(inc_op) | EXPECT_BIT(dec_op) | EXPECT_BIT(BREAK) | EXPECT_BIT(CONTINUE) | EXPECT_BIT(SWITCH);

//FIRST(前缀表达式)：初等项，或以一元 '*' 解引用、'&' 取地址起手
//'*' 同时是乘号，只有出现在表达式开头时才按一元处理
const ExpectSet EXPECT_SET_EXPR_FIRST =
	EXPECT_BIT(I_value) | EXPECT_BIT(INT_ident) | EXPECT_BIT(CHAR_literal) | EXPECT_BIT(STRING_literal) |
	EXPECT_BIT(mul_op) | EXPECT_BIT(AMPER) | EXPECT_BIT(L_bracket) | EXPECT_BIT(sub_op) |
	EXPECT_BIT(invert_op) | EXPECT_BIT(log_not) | EXPECT_BIT(inc_op) | EXPECT_BIT(dec_op);

//FOLLOW(初等项)：可接续的二元运算符与表达式结束符
//语句起始关键字也能结束表达式，但由上层报缺失的分号，此处不列入
//实参之间的逗号由调用解析处消费，故计入 FOLLOW
const ExpectSet EXPECT_SET_EXPR_FOLLOW =
	EXPECT_BIT(add_op) | EXPECT_BIT(sub_op) | EXPECT_BIT(mul_op) | EXPECT_BIT(div_op) |
	EXPECT_BIT(equal_op) | EXPECT_BIT(not_equal_op) |
	EXPECT_BIT(great_then_op) | EXPECT_BIT(great_then_or_equal_op) |
	EXPECT_BIT(less_then_op) | EXPECT_BIT(less_then_or_equal_op) |
	EXPECT_BIT(bit_or) | EXPECT_BIT(bit_xor) | EXPECT_BIT(AMPER) | EXPECT_BIT(shift_left) |
	EXPECT_BIT(shift_right) | EXPECT_BIT(log_or) | EXPECT_BIT(log_and) | EXPECT_BIT(remainder_op) |
	EXPECT_BIT(R_square) | EXPECT_BIT(Semicolon) | EXPECT_BIT(R_bracket) | EXPECT_BIT(COMMA) |
	EXPECT_BIT(R_big_bracket) | EXPECT_BIT(COLON) | EXPECT_BIT(end);

//比较运算符集，供条件表达式检查使用
const ExpectSet EXPECT_SET_COMPARISON =
	EXPECT_BIT(equal_op) | EXPECT_BIT(not_equal_op) |
	EXPECT_BIT(great_then_op) | EXPECT_BIT(great_then_or_equal_op) |
	EXPECT_BIT(less_then_op) | EXPECT_BIT(less_then_or_equal_op);

const char* token_display_name(int t)
{
	if (t >= 0 && t < TK_COUNT)
		return kTokenNames[t];
	return "未知记号";
}

int expect_set_contains(const ExpectSet& set, int t)
{
	if (t < 0 || t >= TK_COUNT)
		return 0;
	return set.test(t);
}

static char set_text_buf[1024];

const char* expect_set_text(const ExpectSet& set)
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

void expect_error(int line, int col, const ExpectSet& set, int actual, long long actual_value)
{
	char actual_buf[64];
	int count = 0;
	int i;

	if (actual == I_value)
		snprintf(actual_buf, sizeof(actual_buf), "整数 %" CWJ_I64, actual_value);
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
