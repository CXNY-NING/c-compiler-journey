#include"ast.h"
#include"token.h"
#include"data.h"
#include<stdlib.h>
#include<string.h>
#include"scanner.h"
#include"Parser.h"
#include"diag.h"
#include"expect.h"
#include"types.h"
#include"stmt.h"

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
	expect_error(line, col, EXPECT_SET_EXPR_FOLLOW, tok, 0);
	diag_panic = 1;
	return A_I_value;
}


// A named array produces an address, while a scalar name denotes a storage location.
Ast_node* resolve_object(const char* name, int line, int col, bool for_store)
{
	int id = find_local(name);
	symbol_table* sym = id >= 0 ? &Local_sym[id] : nullptr;
	int op = A_local_load;
	if (!sym)
	{
		id = find_sym(name);
		if (id >= 0 && !Global_sym[id].is_func)
		{
			sym = &Global_sym[id];
			op = A_global_load;
		}
	}
	if (sym)
	{
		Ast_node* node = make_leaf(op, id, line, col);
		node->type = sym->type;
		if (sym->array_count)
		{
			Ast_node* addr = make_only(A_ADDR, node, 0, line, col);
			addr->type = T_PTR(sym->type);
			return addr;
		}
		return node;
	}

	if (id >= 0)
		diag_error(line, col, E304_NOT_A_FUNC, for_store ?
			"函数 '%s' 不能作为变量赋值" : "函数 '%s' 需要参数列表", name);
	else
	{
		diag_error(line, col, E300_UNDECLARED_ID, "变量 '%s' 未声明", name);
		const char* hint = suggest_sym(name);
		if (hint)
			diag_note(line, col, 0, "是否想输入 '%s'？", hint);
	}
	diag_panic = 1;
	return make_leaf(A_I_value, 0, line, col);
}

static Ast_node* integer(long long value, int line, int col)
{
	Ast_node* node = make_leaf(A_I_value, value, line, col);
	node->type = P_LONG;
	return node;
}

static bool is_null_constant(const Ast_node* node)
{
	return node->op == A_I_value && node->v.int_value == 0 && is_integer(node->type);
}

bool is_assignable(int target, const Ast_node* value)
{
	return value && is_scalar(target) && (target == value->type ||
		(is_integer(target) && is_integer(value->type)) ||
		(T_IS_PTR(target) && is_null_constant(value)));
}

Ast_node* typed_binary(int op, Ast_node* left, Ast_node* right, int line, int col)
{
	Ast_node* node = make_node(op, left, nullptr, right, 0, line, col);
	if (diag_panic || !left || !right)
		return node;

	const int lt = left->type, rt = right->type;
	const bool lp = T_IS_PTR(lt), rp = T_IS_PTR(rt);
	const bool comparison = op >= A_equal_op && op <= A_less_then_or_equal_op;
	if ((op == A_logand || op == A_logor) && is_scalar(lt) && is_scalar(rt))
	{
		node->type = P_INT;
		return node;
	}
	if (is_integer(lt) && is_integer(rt))
	{
		node->type = comparison ? P_INT : (lt == P_LONG || rt == P_LONG ? P_LONG : P_INT);
		return node;
	}
	if (comparison && ((lp && rp && lt == rt) ||
		((op == A_equal_op || op == A_not_equal_op) &&
		 ((lp && is_null_constant(right)) || (rp && is_null_constant(left))))))
	{
		node->type = P_INT;
		return node;
	}
	if (op == A_sub_op && lp && rp && lt == rt && type_size(T_DEREF(lt)) > 0)
	{
		node->type = P_LONG;
		Ast_node* distance = make_node(A_div_op, node, nullptr,
			integer(type_size(T_DEREF(lt)), line, col), 0, line, col);
		distance->type = P_LONG;
		return distance;
	}
	if ((op == A_add_op || op == A_sub_op) &&
		((lp && is_integer(rt)) || (op == A_add_op && rp && is_integer(lt))))
	{
		int pointer_type = lp ? lt : rt;
		int size = type_size(T_DEREF(pointer_type));
		if (size)
		{
			Ast_node*& index = lp ? node->right_node : node->left_node;
			if (size > 1)
				index = make_only(A_SCALE, index, size, line, col);
			node->type = pointer_type;
			return node;
		}
	}
	diag_error(line, col, E308_BAD_TYPE, "运算符两侧的类型不兼容");
	diag_panic = 1;
	return node;
}

static bool is_lvalue(const Ast_node* node)
{
	return node && (node->op == A_local_load || node->op == A_global_load || node->op == A_DEREF);
}

static Ast_node* update(Ast_node* value, bool pre, int direction, int line, int col)
{
	if (diag_panic || !value)
		return value;
	int step = T_IS_PTR(value->type) ? type_size(T_DEREF(value->type)) : 1;
	if (!is_lvalue(value) || !is_scalar(value->type) || step == 0)
	{
		diag_error(line, col, E309_BAD_LVALUE, "自增或自减要求可修改的标量左值");
		diag_panic = 1;
		return value;
	}
	Ast_node* node = make_only(pre ? A_pre_update : A_post_update, value,
		direction * step, line, col);
	node->type = value->type;
	return node;
}

static Ast_node* address_of(Ast_node* value, int line, int col)
{
	if (value->op == A_DEREF)
	{
		Ast_node* address = value->left_node;
		value->left_node = nullptr;
		destroy_Ast(value);
		return address;
	}
	Ast_node* address = make_only(A_ADDR, value, 0, line, col);
	address->type = T_PTR(value->type);
	return address;
}

static Ast_node* member_access(Ast_node* base)
{
	const token op = tok;
	tok = scan();
	if (tok.token != INT_ident)
	{
		match(INT_ident, EXPECT_ONE(INT_ident));
		return base;
	}
	const std::string name = buffer;
	tok = scan();
	const bool dereference = op.token == arrow_op;
	const int type = dereference ? T_DEREF(base->type) : base->type;
	const bool valid = dereference ? T_IS_PTR(base->type) : is_lvalue(base);
	const Member* member = valid ? find_member(type, name) : nullptr;
	if (!member)
	{
		diag_error(op.line, op.col, E308_BAD_TYPE, "无法访问成员 '%s'", name.c_str());
		diag_panic = 1;
		return base;
	}
	Ast_node* address = dereference ? base : address_of(base, op.line, op.col);
	address = make_only(A_member_offset, address, member->offset, op.line, op.col);
	address->type = T_PTR(member->type);
	if (member->count)
		return address;
	Ast_node* result = make_only(A_DEREF, address, 0, op.line, op.col);
	result->type = member->type;
	return result;
}

Ast_node* postfix(Ast_node* base)
{
	while (!diag_panic && (tok.token == L_square || tok.token == dot_op || tok.token == arrow_op))
	{
		if (tok.token != L_square)
		{
			base = member_access(base);
			continue;
		}
		const int line = tok.line, col = tok.col;
		tok = scan();
		Ast_node* index = Prec_express(0);
		match(R_square, EXPECT_ONE(R_square));
		if (diag_panic)
		{
			destroy_Ast(index);
			break;
		}
		if (!T_IS_PTR(base->type) || !is_integer(index->type))
		{
			diag_error(line, col, E308_BAD_TYPE, "下标访问要求指针和整数下标");
			diag_panic = 1;
			destroy_Ast(index);
			break;
		}
		Ast_node* address = typed_binary(A_add_op, base, index, line, col);
		base = make_only(A_DEREF, address, 0, line, col);
		base->type = T_DEREF(address->type);
	}
	if (!diag_panic && (tok.token == inc_op || tok.token == dec_op))
	{
		const token op = tok;
		tok = scan();
		base = update(base, false, op.token == inc_op ? 1 : -1, op.line, op.col);
	}
	return base;
}

// Read one primary expression; postfix operators bind before prefix operators.
Ast_node* Primary(void)
{
	const int line = tok.line, col = tok.col;
	if (tok.token == L_bracket)
	{
		tok = scan();
		Ast_node* inner = Prec_express(0);
		if (!diag_panic)
			match(R_bracket, EXPECT_ONE(R_bracket));
		return inner;
	}
	if (tok.token == I_value || tok.token == CHAR_literal)
	{
		Ast_node* value = integer(tok.int_value, line, col);
		if (tok.token == CHAR_literal)
			value->type = P_CHAR;
		tok = scan();
		return value;
	}
	if (tok.token == STRING_literal)
	{
		Ast_node* value = make_leaf(A_string_literal,
			remember_string_literal(buffer, static_cast<std::size_t>(tok.int_value)), line, col);
		value->type = T_PTR(P_CHAR);
		tok = scan();
		return value;
	}
	if (tok.token == INT_ident)
	{
		char name[Buf_Max + 1];
		strcpy(name, buffer);
		tok = scan();
		if (tok.token == L_bracket)
			return parse_call(name, line, col, 0);
		int value;
		if (find_local(name) < 0 && find_sym(name) < 0 && find_enum_constant(name, value))
		{
			Ast_node* literal = integer(value, line, col);
			literal->type = P_INT;
			return literal;
		}
		return resolve_object(name, line, col, false);
	}
	expect_error(line, col, EXPECT_SET_EXPR_FIRST, tok.token, tok.int_value);
	diag_panic = 1;
	return integer(0, line, col);
}

//前缀表达式：初等项 | '*' 前缀表达式 | '&' 前缀表达式
//'*' 在这里按一元解引用处理，作为乘号时由 Prec_express 在二元位置消费
Ast_node* prefix(void)
{
	int pline = tok.line; int pcol = tok.col;//记录运算符的位置
	Ast_node* operand;
	Ast_node* node;

	if (tok.token == inc_op || tok.token == dec_op)
	{
		const int direction = tok.token == inc_op ? 1 : -1;
		tok = scan();
		return update(prefix(), true, direction, pline, pcol);
	}
	if (tok.token == sub_op || tok.token == invert_op || tok.token == log_not)
	{
		const int op = tok.token;
		tok = scan();
		operand = prefix();
		if (diag_panic || !operand)
			return operand;
		if (!(op == log_not ? is_scalar(operand->type) : is_integer(operand->type)))
		{
			diag_error(pline, pcol, E308_BAD_TYPE, "一元运算符的操作数类型不兼容");
			diag_panic = 1;
			return operand;
		}
		node = make_only(op == sub_op ? A_neg : op == invert_op ? A_invert : A_not,
			operand, 0, pline, pcol);
		node->type = op != log_not && operand->type == P_LONG ? P_LONG : P_INT;
		return node;
	}

	if (tok.token == mul_op)
	{
		tok = scan();
		operand = prefix();
		//恐慌态下不再叠加检查，直接把占位节点交还上层
		if (diag_panic)
			return operand;
		if (operand == NULL || !T_IS_PTR(operand->type) || !type_size(T_DEREF(operand->type)))
		{
			diag_error(pline, pcol, E306_BAD_DEREF, "'*' 的操作数必须是指针");
			diag_panic = 1;
			return operand;
		}
		node = make_only(A_DEREF, operand, 0, pline, pcol);
		node->type = T_DEREF(operand->type);//解引用后的类型是被指向的类型
		return node;
	}
	if (tok.token == AMPER)
	{
		tok = scan();
		operand = prefix();
		if (diag_panic)
			return operand;
		if (!is_lvalue(operand))
		{
			diag_error(pline, pcol, E307_BAD_ADDR, "'&' 的操作数必须是变量");
			diag_panic = 1;
			return operand;
		}
		return address_of(operand, pline, pcol);
	}
	return postfix(Primary());
}

//函数调用：名字已读入，当前记号为 '('
//as_stmt 为 1 时生成 A_call_stmt，语句位置丢弃返回值
Ast_node* parse_call(const char* name, int line, int col, int as_stmt)
{
	int id = find_sym(name);
	if (id == -1)
	{
		diag_error(line, col, E300_UNDECLARED_ID, "函数 '%s' 未声明", name);
		diag_panic = 1;
		return NULL;
	}
	if (find_local(name) >= 0 || !Global_sym[id].is_func)
	{
		diag_error(line, col, E304_NOT_A_FUNC, "'%s' 不是函数，不能调用", name);
		diag_panic = 1;
		return NULL;
	}

	Ast_node* head = NULL;
	Ast_node** tail = &head;
	int nargs = 0;

	//跳过 '('
	tok = scan();
	if (tok.token != R_bracket)
	{
		for (;;)
		{
			Ast_node* arg = Prec_express(0);
			if (diag_panic || nargs == CALL_MAX_ARGS)
			{
				if (!diag_panic)
					diag_error(line, col, E305_TOO_MANY_PARAMS, "调用最多支持 %d 个实参", CALL_MAX_ARGS);
				diag_panic = 1;
				destroy_Ast(arg);
				destroy_Ast(head);
				return nullptr;
			}
			nargs++;
			*tail = make_node(A_arg, arg, NULL, NULL, 0, arg->line, arg->col);
			tail = &(*tail)->right_node;
			if (tok.token == COMMA)
			{
				tok = scan();
				continue;
			}
			break;
		}
	}
	if (tok.token != R_bracket)
	{
		expect_error(tok.line, tok.col, EXPECT_ONE(R_bracket), tok.token, tok.int_value);
		diag_panic = 1;
		destroy_Ast(head);
		return nullptr;
	}
	//吃掉 ')'
	tok = scan();

	//实参个数必须与形参一致，否则被调函数会读到未初始化的参数寄存器
	const auto& function = Global_sym[id];
	if (nargs < function.nparams || (!function.variadic && nargs > function.nparams))
	{
		diag_error(line, col, E302_CALL_ARITY, "函数 '%s' 需要 %d 个实参，但提供了 %d 个",
			name, function.nparams, nargs);
		destroy_Ast(head);
		diag_panic = 1;
		return NULL;
	}

	int index = 0;
	for (auto* arg = head; arg; arg = arg->right_node, index++)
	{
		const Ast_node* value = arg->left_node;
		if ((index < function.nparams && !is_assignable(function.param_types[index], value)) ||
			(index >= function.nparams && !is_scalar(value->type)))
		{
			diag_error(arg->line, arg->col, E308_BAD_TYPE, "函数 '%s' 的第 %d 个实参类型不兼容",
				name, index + 1);
			diag_panic = 1;
			destroy_Ast(head);
			return nullptr;
		}
	}
	Ast_node* call = make_node(as_stmt ? A_call_stmt : A_call, head, NULL, NULL, id, line, col);
	call->type = Global_sym[id].type;//调用结果的类型就是函数的返回类型
	return call;
}

//建立一个完整的抽象语法树
Ast_node* build_Ast(void)
{
	Ast_node* root, *left, *right;
	int op;
	printf("%" CWJ_I64 " \n", tok.int_value);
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