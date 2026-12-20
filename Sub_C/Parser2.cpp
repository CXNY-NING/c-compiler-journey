#include"ast.h"
#include"data.h"
#include"Parser.h"
#include"scanner.h"
#include"diag.h"
#include"expect.h"

#include<stdlib.h>

/*
	显然，在前一种方法中，我们能够看到，编写递归函数，少了很多麻烦，但是，
	在复杂的表达式面前，我们有一个无法避免的问题，那就是，递归调用次数过多！
	一旦递归调用次数过多，就会爆栈，并且在未来加入新的表达式，例如：乘方，对数，等等，
	就需要重新设计递归函数。
	于是，我们引入优先级（虽然也有，在前面），通过手动设置优先级，让计算机通过优先级，自动的去完成
	计算，不仅设计量小，同时，方便后期扩展。
*/

struct BinaryOperator { int ast; int precedence; };

static BinaryOperator binary_operator(int token)
{
	switch (token)
	{
	case log_or: return {A_logor, 1};
	case log_and: return {A_logand, 2};
	case bit_or: return {A_bitor, 3};
	case bit_xor: return {A_bitxor, 4};
	case AMPER: return {A_bitand, 5};
	case equal_op: case not_equal_op: return {token, 6};
	case great_then_op: case great_then_or_equal_op:
	case less_then_op: case less_then_or_equal_op: return {token, 7};
	case shift_left: return {A_shl, 8};
	case shift_right: return {A_shr, 8};
	case add_op: case sub_op: return {token, 9};
	case mul_op: case div_op: return {token, 10};
	case remainder_op: return {A_rem, 10};
	default: return {0, 0};
	}
}

//表达式结束符：除 ; ) } 外，语句起始关键字与块起始 { 也不会合法地跟在表达式之后。
//遇到即结束表达式，交回上层由 semi 等报出缺失的分号，避免把关键字当运算符引发级联错误
static int is_expr_end(int t)
{
	switch (t) {
	case end: case Semicolon: case R_bracket: case R_square: case R_big_bracket: case COMMA:
	case print_op: case INT: case CHAR: case LONG: case INT_ident: case if_op:
	case while_op: case for_op: case do_op: case else_op: case void_op: case RETURN:
	case L_big_bracket: case STRUCT: case UNION: case ENUM:
	case BREAK: case CONTINUE: case SWITCH: case CASE: case DEFAULT: case COLON:
		return 1;
	}
	return 0;
}

// Consume left-associative binary operators according to C precedence.
Ast_node* Prec_express(int low_Prec)
{
	if (diag_panic)
		return make_leaf(A_I_value, 0, tok.line, tok.col);
	Ast_node* left = prefix();
	while (!diag_panic && !is_expr_end(tok.token))
	{
		const BinaryOperator op = binary_operator(tok.token);
		if (!op.ast)
		{
			expect_error(line, col, EXPECT_SET_EXPR_FOLLOW, tok.token, tok.int_value);
			diag_panic = 1;
			break;
		}
		if (op.precedence <= low_Prec)
			break;
		const int line = tok.line, col = tok.col;
		tok = scan();
		Ast_node* right = Prec_express(op.precedence);
		left = typed_binary(op.ast, left, right, line, col);
	}
	return left;
}



