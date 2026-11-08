#include<stdlib.h>

#include"ast.h"
#include"data.h"
#include"token.h"
#include"cg.h"
#include"Parser.h"
#include"scanner.h"
#include"sym.h"
#include"stmt.h"
#include"diag.h"
#include"expect.h"

//同步记号：语句起始关键字或块/表达式/结束边界，恐慌恢复时跳到这里
static int is_sync_token(int t)
{
	switch (t) {
	case print_op: case INT: case INT_ident: case if_op:
	case while_op: case for_op: case do_op: case void_op:
	case L_big_bracket: case L_bracket: case Semicolon:
		return 1;
	}
	return 0;
}

//恐慌恢复：跳过记号直到遇到同步记号或文件结束，避免无限循环
static void skip_to_sync(void)
{
	while (tok.token != end && tok.token != R_big_bracket)
	{
		if (is_sync_token(tok.token))
		{
			//停在同步记号之前，交回上层重新解析该结构（如 do/if 的语句体），不吞掉它
			break;
		}
		tok = scan();
	}
	diag_panic = 0;//已回到同步点，解除恐慌态
}

//判断是否是我们所需要的，set 为该位置的 FIRST / FOLLOW 期望集
void match(int type, unsigned int set)
{
	if (tok.token == type)
	{
		tok = scan();
	}
	else
	{
		//期望记号未出现：按期望集报告，进入恐慌态，不立即退出
		expect_error(tok.line, tok.col, set, tok.token, tok.int_value);
		diag_panic = 1;
	}
}
//分号
void semi()
{
	match(Semicolon, EXPECT_ONE(Semicolon));
}

//变量
void ident(void)
{
	match(INT_ident, EXPECT_ONE(INT_ident));
}


//大括号：左、右
void L_big(void)
{
	match(L_big_bracket, EXPECT_ONE(L_big_bracket));	
}

void R_big(void)
{
	match(R_big_bracket, EXPECT_ONE(R_big_bracket));
}

//小括号：左右
void L_small()
{
	match(L_bracket, EXPECT_ONE(L_bracket));
}

void R_small()
{
	match(R_bracket, EXPECT_ONE(R_bracket));
}

//输出语句
Ast_node* print_stmt(void)
{
	Ast_node* tree;
	int reg;
	//去确认第一个字符是print
	int kwline = tok.line; int kwcol = tok.col;//记录 print 的位置
	match(print_op, EXPECT_ONE(print_op));

	//读取这之后的表达式
	tree = Prec_express(0);
	tree=make_node(A_print_op, tree, NULL, NULL, 0, kwline, kwcol);
	//释放树的内存占用
	return tree;
}
 
//定义语句
void var_declaration(void)
{
	//确保以int起手
	match(INT, EXPECT_ONE(INT));
	//下一个是变量
	ident();
	//已在恐慌态则放弃本语句，交由 compound_statement 恢复
	if (diag_panic)
		return;
	add_new_sym(buffer);
	//转化为汇编语句
	gen_globsym(buffer);
	semi();
}

//赋值语句
Ast_node* assignment_statement(void)
{
	Ast_node* tree,*left,*right;
	int id;
	//确保以变量起手
	int idline = tok.line; int idcol = tok.col;//记录变量的位置
	ident();
	//已在恐慌态则放弃本语句，交由 compound_statement 恢复
	if (diag_panic)
		return NULL;

	//赋值之前确保，在符号表中，我们已经有了定义
	if ((id=find_sym(buffer)) == -1)
	{
		diag_error(idline, idcol, E300_UNDECLARED_ID, "变量 '%s' 未声明", buffer);
		//拼写相近时补一条建议
		const char* hint = suggest_sym(buffer);
		if (hint)
			diag_note(idline, idcol, 0, "是否想输入 '%s'？", hint);
		diag_panic = 1;
		return NULL;
	}

	//将变量放在右子树
	right = make_leaf(A_Lident, id, idline, idcol);

	//读取=
	int eqline = tok.line; int eqcol = tok.col;//记录 = 的位置
	match(assign_op, EXPECT_ONE(assign_op));

	//读取表达式
	left = Prec_express(0);
	
	//建立赋值语句完整的语法树
	tree = make_node(A_assign_op, left, NULL,right, 0, eqline, eqcol);

	return tree;
}

//if语句
Ast_node* if_stmt(void)
{
	Ast_node* left,*mid,*right=NULL;
	
	//匹配if
	int ifline = tok.line; int ifcol = tok.col;//记录 if 的位置
	match(if_op, EXPECT_ONE(if_op));
	L_small();
	//计算判断表达式
	left = Prec_express(0);
	
	//恐慌态下左子树为占位节点，跳过该检查以免误报
	if (!diag_panic && (left->op<A_equal_op || left->op>A_less_then_or_equal_op))
	{
		diag_error(tok.line, tok.col, E201_EXPECTED_TOKEN, "if 条件应为比较表达式，可用运算符：%s", expect_set_text(EXPECT_SET_COMPARISON));
		diag_panic = 1;
		return NULL;
	}
	R_small();
	//再读取第一个语法块
	mid = compound_statement();

	//再寻找是否有else部分
	if (tok.token == else_op)
	{
		tok = scan();
		right = compound_statement();
	}

	left = make_node(A_if, left, mid, right, 0, ifline, ifcol);
	return left;
}

//while循环
Ast_node* while_stmt(void)
{
	//读取while字符
	int whline = tok.line; int whcol = tok.col;//记录 while 的位置
	match(while_op, EXPECT_ONE(while_op));

	//读取左括号
	L_small();

	Ast_node* condition;
	//读取布尔表达式
	condition = Prec_express(0);

	//恐慌态下条件为占位节点，跳过该检查以免误报
	if (!diag_panic && (condition->op<equal_op || condition->op>less_then_or_equal_op))
	{
		diag_error(tok.line, tok.col, E201_EXPECTED_TOKEN, "while 条件应为比较表达式，可用运算符：%s", expect_set_text(EXPECT_SET_COMPARISON));
		diag_panic = 1;
		return NULL;
	}

	//读取右括号
	R_small();

	Ast_node* stmt;
	stmt = compound_statement();
	Ast_node* res = make_node(A_while_op, condition, stmt, NULL, 0, whline, whcol);

	return res;
}

//for语句
//我们将其拆解成两个部分，前置定义部分，while循环部分
Ast_node* for_stmt(void)
{
	//读取for (
	int forline = tok.line; int forcol = tok.col;//记录 for 的位置
	match(for_op, EXPECT_ONE(for_op));
	L_small();

	//读取前置条件
	Ast_node* preop_stmt;
	preop_stmt = small_stmt();
	semi();
	//读取判断条件
	Ast_node* condition;
	condition = Prec_express(0);
	semi();

	//读取后置条件
	Ast_node* postop_stmt;
	postop_stmt = small_stmt();
	R_small();

	//执行语句
	Ast_node* run_stmt;
	run_stmt = compound_statement();

	//先将执行语句+后置条件打包起来,再将条件语句+它们以while的形式打包起来
	run_stmt = make_node(A_glue, run_stmt, NULL, postop_stmt, 0, forline, forcol);
	run_stmt = make_node(A_while_op, condition, run_stmt, NULL, 0, forline, forcol);

	//最后再将for打包起来
	Ast_node* tree;
	tree = make_node(A_glue, preop_stmt, NULL, run_stmt, 0, forline, forcol);
	return tree;
}

//do_while循环
Ast_node* do_while_stmt(void)
{
	//读取do
	int doline = tok.line; int docol = tok.col;//记录 do 的位置
	match(do_op, EXPECT_ONE(do_op));

	//读取循环体
	Ast_node *run_stmt;
	run_stmt = compound_statement();

	//读取while (
	match(while_op, EXPECT_ONE(while_op));
	L_small();

	//读取判断条件
	Ast_node *condition;
	condition = Prec_express(0);
	//恐慌态下条件为占位节点，跳过该检查以免误报
	if (!diag_panic && (condition->op<equal_op || condition->op>less_then_or_equal_op))
	{
		diag_error(tok.line, tok.col, E201_EXPECTED_TOKEN, "do-while 条件应为比较表达式，可用运算符：%s", expect_set_text(EXPECT_SET_COMPARISON));
		diag_panic = 1;
		return NULL;
	}

	//右括号 ;
	R_small();
	semi();

	Ast_node* tree;
	tree = make_node(A_do, condition, run_stmt, NULL, 0, doline, docol);
	return tree;
}

//简单语句
Ast_node* small_stmt(void)
{
	Ast_node* tree;
	switch (tok.token)
	{
	case print_op:
		tree = print_stmt();
		break;
	case INT:
		var_declaration();
		tree = NULL;
		break;
	case Semicolon:
		tok = scan();//吞掉孤立的分号，当作空语句，不报错
		tree = NULL;
		break;
	case INT_ident:
		tree = assignment_statement();
		break;
	case if_op:
		tree = if_stmt();
		break;
	case while_op:
		tree = while_stmt();
		break;
	case for_op:
		tree = for_stmt();
		break;
	case do_op:
		tree = do_while_stmt();
		break;
	default:
		expect_error(tok.line, tok.col, EXPECT_SET_STMT_FIRST, tok.token, tok.int_value);
		diag_panic = 1;
		return NULL;
	}
	return tree;
}

//复杂语句
Ast_node* compound_statement(void)
{
	Ast_node* left=NULL;
	Ast_node* tree;
	int before_line, before_col, before_token;
	int nested;

	//读取左大括号
	L_big();
	//块起始不匹配则放弃本块，避免把块外记号误当块内语句
	if (diag_panic)
		return left;
	while (1)
	{
		before_line = tok.line;
		before_col = tok.col;
		before_token = tok.token;
		//文件结束仍未闭合块，停止解析以避免死循环
		if (tok.token == end)
		{
			expect_error(tok.line, tok.col, EXPECT_ONE(R_big_bracket), tok.token, tok.int_value);
			diag_panic = 1;
			return left;
		}
		//处于恐慌态则先跳到同步点再继续
		if (diag_panic)
			skip_to_sync();
		if (tok.token == R_big_bracket)
		{
			//只是一个空的大括号
			R_big();
			return left;
		}
		
		//恐慌恢复后残留的块起始记号，按嵌套语句块解析，避免反复报同一处
		nested = 0;
		if (tok.token == L_big_bracket)
		{
			tree = compound_statement();
			nested = 1;
		}
		else
			tree = small_stmt();
		//恐慌态下不再补分号，避免对同一个残留记号连报假错
		if (!diag_panic && !nested && tree != NULL &&
			(tree->op == A_print_op || tree->op == A_assign_op))
		{
			semi();
		}

		if (tree != NULL)
		{//如果右边挂了东西，那么再看看左子树
			//如果左子树没有挂东西，那么就放在左子树上，如果有，就做一个新的节点综合这两个子树
			if (left == NULL)
			{
				left = tree;
			}
			else
			{
				left = make_node(A_glue, left, NULL, tree, 0, tree->line, tree->col);
			}
		}
		//一轮下来记号没动，说明同步点无人消费，强制前进以免死循环
		if (tok.token == before_token && tok.line == before_line && tok.col == before_col)
			tok = scan();
	}
}

//函数
Ast_node* function(void)
{
	//读取void
	int vline = tok.line; int vcol = tok.col;//记录 void 的位置
	match(void_op, EXPECT_SET_FUNC_START);
	//函数头不匹配时直接放弃，避免对残留记号连报假错
	if (diag_panic)
		return NULL;

	//变量名
	ident();
	//已在恐慌态则放弃函数签名解析，交由后续恢复，避免对残留名做符号表操作
	if (diag_panic)
		return NULL;
	int name_point=add_new_sym(buffer);

	//()
	L_small();
	R_small();

	//读取函数内容
	Ast_node* tree = compound_statement();


	tree = make_only(A_void, tree, name_point, vline, vcol);
	return tree;

}