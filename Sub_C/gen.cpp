#include"data.h"
#include"ast.h"
#include"cg.h"

//当前正在生成的函数，return 需要它的末尾标签
#include<vector>
#include<utility>

static int cur_gen_func = -1;
static int break_label = -1;
static int continue_label = -1;

static int get_ans(Ast_node* root, int reg, int upper_op);

//函数调用：实参逐个求值后压栈，再交给 cg_call 弹进参数寄存器
static int get_call_ast(Ast_node* root)
{
	int id = root->v.id;
	int nargs = 0;
	Ast_node* arg = root->left_node;
	while (arg != NULL)
	{
		int reg = get_ans(arg->left_node, -1, A_call);
		cg_push_reg(reg);
		nargs++;
		arg = arg->right_node;
	}
	//语句位置的调用丢弃返回值；返回类型决定用哪条指令取 %rax
	if (root->op == A_call_stmt)
	{
		int reg = cg_call(Global_sym[id].name, nargs, Global_sym[id].type, Global_sym[id].variadic);
		free_reg(reg);
		return -1;
	}
	return cg_call(Global_sym[id].name, nargs, Global_sym[id].type, Global_sym[id].variadic);
}

//return：算出返回值放进 %rax，再跳到函数末尾
static int get_return_ast(Ast_node* root)
{
	int reg = -1;
	if (root->left_node != NULL)
		reg = get_ans(root->left_node, -1, A_return);
	if (cur_gen_func >= 0)
		cg_return_value(reg, Global_sym[cur_gen_func].end_label, Global_sym[cur_gen_func].type);
	return -1;
}

//函数定义：先开栈帧并保存形参，再翻译函数体，最后放末尾标签
int get_func_ast(Ast_node* root)
{
	int id = root->v.id;
	int i;

	cg_fun_preamble(Global_sym[id].name);
	cg_fun_frame(Global_sym[id].frame_size);
	//形参按声明顺序占前几个栈槽，与 Local_sym 的前 nparams 项对应
	for (i = 0; i < Global_sym[id].nparams; i++)
		cg_store_param(i, Local_sym[i].offset, Local_sym[i].type);

	cur_gen_func = id;
	get_ans(root->left_node, -1, A_func);
	free_all_reg();
	cur_gen_func = -1;

	//所有 return 都跳到这个标签，再统一收尾
	cg_label(Global_sym[id].end_label);
	cg_fun_postamble(Global_sym[id].type != P_VOID);
	return -1;
}

static int get_address(Ast_node* node)
{
	if (node->op == A_DEREF)
		return get_ans(node->left_node, -1, A_ADDR);
	if (node->op == A_global_load)
		return cg_global_address(Global_sym[node->v.id].name);
	return cg_address(Local_sym[node->v.id].offset);
}

static void condition_jump(Ast_node* node, int destination, int context)
{
	const int op = node->op;
	if (op >= A_equal_op && op <= A_less_then_or_equal_op)
		get_ans(node, destination, context);
	else
		cg_jump_if(get_ans(node, -1, 0), context == A_do, destination);
	free_all_reg();
}

static int get_for_ast(Ast_node* root);

static int get_switch_ast(Ast_node* root)
{
	const int old_break = break_label;
	const int done = label++;
	break_label = done;
	int fallback = done;
	std::vector<std::pair<Ast_node*, int>> cases;
	int selection = get_ans(root->left_node, -1, 0);
	for (auto* branch = root->right_node; branch; branch = branch->right_node)
	{
		const int target = label++;
		cases.emplace_back(branch, target);
		if (branch->op == A_default)
			fallback = target;
		else
			cg_case_jump(selection, branch->v.int_value, target);
	}
	free_all_reg();
	cg_jump(fallback);
	for (const auto& branch : cases)
	{
		cg_label(branch.second);
		get_ans(branch.first->left_node, -1, 0);
		free_all_reg();
	}
	cg_label(done);
	break_label = old_break;
	return -1;
}

//翻译AST
static int get_ans(Ast_node* root ,int reg,int upper_op)
{
	int left_reg = -1, right_reg = -1;
	int op;

	//空语句块（如函数体或 if 块内没有语句）在树上就是空结点
	if (root == NULL)
		return -1;

	op = root->op;
	switch (op)
	{
		case A_if:
			return get_if_ast(root);
			break;
		case A_for: return get_for_ast(root);
		case A_switch: return get_switch_ast(root);
		case A_break:
			if (break_label == -1)
				break_label = label++;
			cg_jump(break_label);
			return -1;
		case A_continue:
			if (continue_label == -1)
				continue_label = label++;
			cg_jump(continue_label);
			return -1;
		case A_while_op:
			return get_while_ast(root);
			break;
		case A_do:
			return get_do_ast(root);
			break;
		case A_func:
			return get_func_ast(root);
			break;
		case A_call:
		case A_call_stmt:
			return get_call_ast(root);
			break;
		case A_ADDR:
			return get_address(root->left_node);
		case A_pre_update: case A_post_update:
			return cg_update_at(get_address(root->left_node), root->type,
				static_cast<int>(root->v.int_value), op == A_pre_update);
		case A_logor: case A_logand:
		{
			int done = label++;
			int value = cg_unary(A_logand, get_ans(root->left_node, -1, op));
			cg_jump_if(value, op == A_logor, done);
			int other = cg_unary(A_logand, get_ans(root->right_node, -1, op));
			cg_move(other, value);
			free_reg(other);
			cg_label(done);
			return value;
		}
		case A_return:
			return get_return_ast(root);
			break;
		case A_glue:
			get_ans(root->left_node, -1, op);
			free_all_reg();
			get_ans(root->right_node, -1, op);
			free_all_reg();
			return -1;
	}

	if (root->left_node)
	{
		left_reg = get_ans(root->left_node,-1,op);
	}
	if (root->right_node)
	{
		right_reg = get_ans(root->right_node,left_reg,op);
	}
	switch (op)//+ - * / int semicolon ident = 
	{
		case A_add_op:
			return cg_add(left_reg, right_reg);
			break;
		case A_sub_op:
			return cg_sub(left_reg, right_reg);
			break;
		case A_mul_op:
			return cg_mul(left_reg, right_reg);
			break;
		case A_div_op:
			return cg_div(left_reg, right_reg);
			break;
		case A_rem: case A_bitor: case A_bitxor: case A_bitand: case A_shl: case A_shr:
			return cg_bitwise(op, left_reg, right_reg, root->type);
		case A_neg: case A_invert: case A_not:
			return cg_unary(op, left_reg);
		case A_I_value:
			return cg_int(root->v.int_value);
			break;
		case A_local_load:
			return cg_loadlocal(Local_sym[root->v.id].offset, Local_sym[root->v.id].type);
			break;
		case A_string_literal:
			return cg_string_address(string_literal(root->v.id), label++);
		case A_global_decl:
		{
			const auto& sym = Global_sym[root->v.id];
			cg_global(sym.name, sym.type, sym.array_count);
			return -1;
		}
		case A_global_load:
			return cg_loadglobal(Global_sym[root->v.id].name, root->type);
		case A_global_store:
			return cg_storeglobal(reg, Global_sym[root->v.id].name, root->type);
		case A_indirect_store:
			return cg_store_indirect(reg, left_reg, root->type);
		case A_member_offset:
			return cg_offset(left_reg, static_cast<int>(root->v.int_value));
		case A_SCALE:
			return cg_scale(left_reg, (int)root->v.int_value);
		case A_local_store:
			return cg_storelocal(reg, Local_sym[root->v.id].offset, Local_sym[root->v.id].type);
			break;
		case A_DEREF:
			return cg_deref(left_reg, root->type);
			break;
		case A_assign_op:
			return right_reg;
			break;
		case A_equal_op:
		case A_not_equal_op:			
		case A_great_then_op:		
		case A_great_then_or_equal_op:			
		case A_less_then_op:			
		case A_less_then_or_equal_op:
			if (upper_op == A_if|| upper_op == A_while_op|| upper_op == A_do)
			{
				return cg_compare_and_jump(root->op, left_reg, right_reg, reg, upper_op);
			}
			else
			{
				return cg_compare_and_set(root->op, left_reg, right_reg);
			}
		case A_print_op:
			cg_printint(left_reg);
			free_all_reg();
			return -1;
			break;
		default:
			fprintf(stderr, "error:检测到未能识别的内容 %d\n", op);
	}
	return -1;
}

//if语句翻译的的前置工作
static int New_label(void)
{
	return label++;
}


//if语法树的翻译
int get_if_ast(Ast_node* root)
{
	//我们需要两个出口，if之后紧跟的语法块中的结尾位置，和else结束之后的语法块位置
	int Lfalse, Lend;

	Lfalse = New_label();
	//如果有else
	if (root->right_node)
	{
		Lend = New_label();
	}

	//计算判断语句,并且跳转到不符合该条件的位置去
	condition_jump(root->left_node, Lfalse, root->op);

	//翻译if之后的语法块
	get_ans(root->mid_node, -1, root->op);
	free_all_reg();

	//若有else，一旦进入这个语法块，就要跳转到else语法块执行完的地方
	if (root->right_node)
	{
		cg_jump(Lend);
	}

	//现在放下为否的标签
	cg_label(Lfalse);

	//如果有else，则继续翻译else部分
	if (root->right_node)
	{
		get_ans(root->right_node, -1,root->op);
		free_all_reg();
		cg_label(Lend);
	}
	return -1;
}

//while语法树的翻译
int get_while_ast(Ast_node* root)
{
	//我们需要两个标签，lstart：当条件为真时，自动跳转到这个位置。lend:当条件为假时，直接继续后边的代码
	int lstart, lend;
	lstart = New_label();
	lend = New_label();
	const int old_break = break_label;
	const int old_continue = continue_label;
	break_label = lend;
	continue_label = lstart;

	//先放置入口label，再计算表达式
	cg_label(lstart);
	condition_jump(root->left_node, lend, root->op);
	//再翻译条件为真时的语句
	get_ans(root->mid_node, -1, root->op);
	free_all_reg();
	//跳转至开头
	cg_jump(lstart);

	//放置出口
	cg_label(lend);
	break_label = old_break;
	continue_label = old_continue;

	return -1;
}

static int get_for_ast(Ast_node* root)
{
	const int start = New_label();
	const int done = New_label();
	const int old_break = break_label;
	const int old_continue = continue_label;
	break_label = done;
	continue_label = -1;
	cg_label(start);
	condition_jump(root->left_node, done, A_while_op);
	get_ans(root->mid_node, -1, A_glue);
	free_all_reg();
	if (continue_label != -1)
		cg_label(continue_label);
	get_ans(root->right_node, -1, A_glue);
	free_all_reg();
	cg_jump(start);
	cg_label(done);
	break_label = old_break;
	continue_label = old_continue;
	return -1;
}

int get_do_ast(Ast_node* root)
{
	const int start = New_label();
	const int old_break = break_label;
	const int old_continue = continue_label;
	break_label = -1;
	continue_label = -1;

	cg_label(start);
	get_ans(root->mid_node, -1, root->op);
	free_all_reg();
	if (continue_label != -1)
		cg_label(continue_label);
	condition_jump(root->left_node, start, root->op);
	if (break_label != -1)
		cg_label(break_label);
	break_label = old_break;
	continue_label = old_continue;
	return -1;
}

int gen_ast(Ast_node* root)
{
	return get_ans(root, -1, 0);
}

void gen_printint(int reg)
{
	 cg_printint(reg);
}

void gen_postamble(void)
{
	cg_postamble();
}

void gen_preamble(void)
{
	cg_preamble();
}

void gen_free_all_reg(void)
{
	free_all_reg();
}

//汇总函数
void general_code(Ast_node* root)
{
	//最终答案的目标寄存器
	int reg;

	//前置代码
	gen_preamble();

	reg=get_ans(root,-1,root->op);
	//输出最终寄存器的值
	gen_printint(reg);

	//后置代码
	gen_postamble();
}