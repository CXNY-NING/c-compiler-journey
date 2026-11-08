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

//首先，定义一些基础的优先级

static int OpPrec[] = {
						0,//end
						20,20,//+ -
						30,30,// * /
						10,10,//== !=
						10,10,10,10// lt,le,gt,ge
					  };//end  +  - * / 优先级依次递增

//绑定优先级
static int connect_Prec(token T)
{
	if (T.token >= end && T.token < I_value)
	{
		return OpPrec[T.token];
	}
	//恐慌态下返回低优先级，使表达式解析安全退出
	if (diag_panic)
		return 0;
	//正常解析不应到达此处：报告错误并进入恐慌态，不立即退出
	expect_error(line, col, EXPECT_SET_EXPR_FOLLOW, T.token, T.int_value);
	diag_panic = 1;
	return 0;
}

//表达式结束符：除 ; ) } 外，语句起始关键字与块起始 { 也不会合法地跟在表达式之后。
//遇到即结束表达式，交回上层由 semi 等报出缺失的分号，避免把关键字当运算符引发级联错误
static int is_expr_end(int t)
{
	switch (t) {
	case end: case Semicolon: case R_bracket: case R_big_bracket:
	case print_op: case INT: case INT_ident: case if_op:
	case while_op: case for_op: case do_op: case else_op: case void_op:
	case L_big_bracket:
		return 1;
	}
	return 0;
}

//传入一个优先级，通过这个优先级，判断，我们读取的这一部分是高还是低优先级
Ast_node* Prec_express(int low_Prec)
{
	Ast_node* left, * right;
	int op;
	int now_Prec;
	int opline, opcol;//运算符的位置

	//已在恐慌态则返回一个占位叶子，避免对占位节点做解引用
	if (diag_panic)
		return make_leaf(A_I_value, 0, tok.line, tok.col);

	//先完成对数字的读取
	left = Primary();

	//在观察符号
	tok = scan();
	//表达式结束符：; ) } 以及语句起始关键字、块起始 { 都不可能合法地跟在表达式后，遇到即结束
	if (is_expr_end(tok.token))
	{
		return left;//读完了 ;
	}
	op = connect(tok.token);
	opline = tok.line; opcol = tok.col;//记录运算符的位置
	now_Prec = connect_Prec(tok);

	while (now_Prec > low_Prec)
	{
		tok = scan();
		right = Prec_express(now_Prec);
		
		//再链接回来
		left = make_node(op, left, NULL,right, 0, opline, opcol);
		//表达式结束符同样包含语句关键字与 {，遇之交回上层处理
		if (is_expr_end(tok.token))
		{
			return left;
		}
		op = connect(tok.token);
		opline = tok.line; opcol = tok.col;//记录运算符的位置
		now_Prec = connect_Prec(tok);
	}
	return left;
}



