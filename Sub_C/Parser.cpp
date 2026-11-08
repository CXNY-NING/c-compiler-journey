#include"ast.h"
#include"token.h"
#include"data.h"
#include<stdlib.h>
#include"scanner.h"
#include"diag.h"

/*
//将token中的类型与ast中的操作数链接起来 token->ast_op
int connect(int tok)
{
	int res;
	switch (tok)
	{
		case add_op:
			res = int_add;// +
			break;
		case sub_op:
			res = int_sub;// -
			break;
		case mul_op:
			res = int_mul;// *
			break;
		case div_op:
			res = int_div;// /
			break;
		case I_value:
			res = int_node;//int
			break;
		case end:
			res = ast_end;//end
			break;
		case Semicolon:
			res = A_sem;
			break;
		case INT_ident:
			res = A_ident;
			break;
		case assign_op:
			res = A_Assign;
			break;
	default:
		//已在恐慌态时返回安全值，避免崩溃；正常解析不应到达此处
		if (diag_panic)
			return A_I_value;
		//未知符号
		fprintf(stderr, "error:未知操作数,在%d行\n", line);
		exit(1);
	}

	return res;
}
*/

int connect(int tok)
{
	//运算符记号位于 end 与 I_value 之间；其余记号不应出现在运算符位置
	if (tok > 0 && tok < I_value)
	{
		return tok;
	}
	//恐慌态下返回安全值，交由上层恢复，避免崩溃
	if (diag_panic)
		return A_I_value;
	//正常解析不应到达此处：报告错误并进入恐慌态，不立即退出
	diag_error(line, col, E201_EXPECTED_TOKEN, "表达式中出现不符合语法的符号 '%s'", tokens_type[tok]);
	diag_panic = 1;
	return A_I_value;
}


//基本的抽象语法树单元
Ast_node* Primary(void)
{
	Ast_node* temp_ast_node;
	int id;

	switch (tok.token)
	{
		case I_value://零元操作码
			temp_ast_node = make_leaf(A_I_value,tok.int_value, tok.line, tok.col);
			break;
		case INT_ident:
			id = find_sym(buffer);
			if (id == -1)
			{
				diag_error(tok.line, tok.col, E300_UNDECLARED_ID, "变量 '%s' 未声明", buffer);
				//拼写相近时补一条建议
				{
					const char* hint = suggest_sym(buffer);
					if (hint)
						diag_note(tok.line, tok.col, 0, "是否想输入 '%s'？", hint);
				}
				diag_panic = 1;
				temp_ast_node = make_leaf(A_INT_ident, -1, tok.line, tok.col);
				break;
			}
			temp_ast_node = make_leaf(A_INT_ident, id, tok.line, tok.col);
			break;
		default://不符合现有语法
			diag_error(tok.line, tok.col, E201_EXPECTED_TOKEN, "表达式中出现不符合语法的符号 '%s'", tokens_type[tok.token]);
			diag_panic = 1;
			temp_ast_node = make_leaf(A_I_value, 0, tok.line, tok.col);
	}
	return temp_ast_node;
}

//建立一个完整的抽象语法树
Ast_node* build_Ast(void)
{
	Ast_node* root, *left, *right;
	int op;
	printf("%d \n", tok.int_value);
	//先处理左子树，一个合法的表达式当然是以数字开头，当然，我们这里先不考虑括号问题
	left = Primary();

	//再读取下一个字符，符号
	tok = scan();
	if (tok.token == end)
	{//就把左子树直接返回
		return left;
	}
	printf("%s", tokens_type[tok.token]);
	op = connect(tok.token);


	//再处理右子树,先读取一个数字
	tok = scan();
	right = build_Ast();

	//最后将左右子树挂在当前根节点的左右即可，
	root = make_node(op, left, NULL,right, 0, tok.line, tok.col);
	return root;
}
//注：这样写，当然是错的，我们现在不考虑优先级，默认大家所有人的优先级的是一致的
//并且，我们会发现，这样的递归函数，越早出现的数字会越晚去进行计算，每个节点的左子树只有一层
//但是右子树，会有很多层

//完整解释树，再返回答案
int InterpretAst(Ast_node* root)
{
	//先处理左子树的答案
	int left_ans;
	if (root->left_node != NULL)
	{//如果有左子树，那么，递归计算
		left_ans = InterpretAst(root->left_node);
	}

	//再处理右子树
	int right_ans;
	if(root->right_node!=NULL)
	{//如果有右子树，那么，递归计算
		right_ans = InterpretAst(root->right_node);
	}

	//当，左右子树的值都计算完毕时，我们根据当前节点的op来确定计算方法
	int ans;
	switch (root->op)
	{
		case A_add_op:
			ans = left_ans + right_ans;
			printf("%d + %d\n", left_ans, right_ans);
			break;
		case A_sub_op:
			ans = left_ans - right_ans;
			printf("%d - %d\n", left_ans, right_ans);
			break;
		case A_mul_op:
			ans = left_ans * right_ans;
			printf("%d * %d\n", left_ans, right_ans);
			break;
		case A_div_op:
			ans = left_ans / right_ans;
			printf("%d / %d\n", left_ans, right_ans);
			break;
		case A_I_value:
			ans = root->v.int_value;
			break;
		default:
			fprintf(stderr, "error:遇到了无法识别的表示符 %d", root->op);
			exit(1);
	}
	return ans;
}