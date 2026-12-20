#include<stdlib.h>
#include<string.h>
#include<cstdio>
#include<vector>
#include<string>
#include<algorithm>
#include<climits>
#include<set>
#include<utility>

#include"ast.h"
#include"types.h"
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
	if (t == SWITCH || t == CASE || t == DEFAULT || t == BREAK || t == CONTINUE ||
		t == STRUCT || t == UNION || t == ENUM)
		return 1;
	switch (t) {
	case print_op: case INT: case CHAR: case INT_ident: case if_op:
	case while_op: case for_op: case do_op: case void_op: case RETURN:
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
void match(int type, const ExpectSet& set)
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
	//去确认第一个字符是print
	int kwline = tok.line; int kwcol = tok.col;//记录 print 的位置
	match(print_op, EXPECT_ONE(print_op));

	//读取这之后的表达式
	tree = Prec_express(0);
	if (!diag_panic && (!tree || !is_scalar(tree->type)))
	{
		diag_error(kwline, kwcol, E308_BAD_TYPE, "print 需要标量表达式");
		diag_panic = 1;
	}
	tree=make_node(A_print_op, tree, NULL, NULL, 0, kwline, kwcol);
	//释放树的内存占用
	return tree;
}
 
static int type_keyword(void);
static int pointer_suffix(int base);
static int array_count(int type);
static int parse_record(bool is_union);
static int parse_enum(void);
static int cur_func_id = -1;
static int loop_depth = 0;
static int break_depth = 0;

static Ast_node* loop_body(void)
{
	++loop_depth;
	++break_depth;
	Ast_node* body = compound_statement();
	--break_depth;
	--loop_depth;
	return body;
}

//当前记号若是类型关键字，返回对应类型并前进一格；否则返回 -1 且不动
//变量声明、函数返回类型、形参表共用这一处，加新类型只改这里
static int type_keyword(void)
{
	switch (tok.token)
	{
	case CHAR:
		match(CHAR, EXPECT_ONE(CHAR));
		return P_CHAR;
	case INT:
		match(INT, EXPECT_ONE(INT));
		return P_INT;
	case LONG:
		match(LONG, EXPECT_ONE(LONG));
		return P_LONG;
	case STRUCT: return parse_record(false);
	case UNION: return parse_record(true);
	case ENUM: return parse_enum();
	case INT_ident:
	{
		const int type = find_type_alias(buffer);
		if (type < 0 || (cur_func_id >= 0 && find_local(buffer) >= 0))
			return -1;
		tok = scan();
		return type;
	}
	}
	return -1;
}

//类型关键字后面可以跟若干 '*'，每跟一个就升一级指针
//int *p、char **q 与 int* p 三种写法等价
static int pointer_suffix(int base)
{
	int type = base;
	while (tok.token == mul_op)
	{
		type = T_PTR(type);
		tok = scan();
	}
	return type;
}

// A bounded first implementation of one-dimensional, fixed-size arrays.
static int array_count(int type)
{
	if (tok.token != L_square)
		return 0;
	tok = scan();
	if (tok.token != I_value || tok.int_value <= 0 || tok.int_value > 65536 || !type_size(type) ||
		tok.int_value * type_size(type) > 16 * 1024 * 1024)
	{
		diag_error(tok.line, tok.col, E308_BAD_TYPE, "数组需要完整元素类型、1 至 65536 个元素且占用不超过 16 MiB");
		diag_panic = 1;
		return 0;
	}
	int count = (int)tok.int_value;
	tok = scan();
	match(R_square, EXPECT_ONE(R_square));
	return count;
}

static int parse_record(bool is_union)
{
	const token start = tok;
	tok = scan();
	std::string tag;
	if (tok.token == INT_ident)
	{
		tag = buffer;
		tok = scan();
	}
	if (tag.empty() && tok.token != L_big_bracket)
	{
		match(INT_ident, EXPECT_ONE(INT_ident) | EXPECT_ONE(L_big_bracket));
		return P_NONE;
	}

	const int type = declare_record(tag, is_union);
	if (type < 0 || (tok.token == L_big_bracket &&
		(cur_func_id >= 0 || record_is_defined(type))))
	{
		diag_error(start.line, start.col, E308_BAD_TYPE, "复合类型重复、冲突或定义位置不受支持");
		diag_panic = 1;
		return P_NONE;
	}
	if (tok.token != L_big_bracket)
		return type;
	tok = scan();

	std::vector<Member> members;
	while (!diag_panic && tok.token != R_big_bracket && tok.token != end)
	{
		const token start = tok;
		int base = type_keyword();
		if (base <= P_VOID)
		{
			diag_error(start.line, start.col, E308_BAD_TYPE, "期望有效的成员类型");
			diag_panic = 1;
			break;
		}
		int field_type = pointer_suffix(base);
		bool more = true;
		while (more && !diag_panic)
		{
			if (tok.token != INT_ident)
			{
				ident();
				break;
			}
			std::string field = buffer;
			tok = scan();
			int count = array_count(field_type);
			if (std::any_of(members.begin(), members.end(),
				[&field](const Member& member) { return member.name == field; }))
			{
				diag_error(start.line, start.col, E301_DUPLICATE, "重复的成员 '%s'", field.c_str());
				diag_panic = 1;
				break;
			}
			members.push_back({field, field_type, count, 0});
			more = tok.token == COMMA;
			if (more)
			{
				tok = scan();
				field_type = pointer_suffix(base);
			}
		}
		if (!diag_panic)
			semi();
	}
	if (diag_panic)
		return P_NONE;
	R_big();
	if (!diag_panic && !define_record(type, std::move(members)))
	{
		diag_error(start.line, start.col, E308_BAD_TYPE, "复合类型为空、成员类型未完成或布局过大");
		diag_panic = 1;
	}
	return type;
}

static bool ordinary_name_in_use(const std::string& name)
{
	int ignored;
	return find_sym(name.c_str()) >= 0 || find_type_alias(name) >= 0 ||
		find_enum_constant(name, ignored);
}

static int parse_enum(void)
{
	const token start = tok;
	tok = scan();
	std::string tag;
	if (tok.token == INT_ident)
	{
		tag = buffer;
		tok = scan();
	}
	if (tok.token != L_big_bracket)
	{
		if (!tag.empty() && enum_tag_exists(tag))
			return P_INT;
		diag_error(start.line, start.col, E308_BAD_TYPE, "枚举类型尚未定义");
		diag_panic = 1;
		return P_NONE;
	}
	if (cur_func_id >= 0 || (!tag.empty() && !declare_enum_tag(tag)))
	{
		diag_error(start.line, start.col, E301_DUPLICATE, "枚举定义重复或位置不受支持");
		diag_panic = 1;
		return P_NONE;
	}
	tok = scan();
	long long next = 0;
	do
	{
		const token position = tok;
		if (tok.token != INT_ident)
		{
			ident();
			break;
		}
		std::string name = buffer;
		tok = scan();
		if (tok.token == assign_op)
		{
			tok = scan();
			const bool minus = tok.token == sub_op;
			if (minus)
				tok = scan();
			if (tok.token != I_value || tok.int_value < 0 ||
				tok.int_value > static_cast<long long>(INT_MAX) + (minus ? 1 : 0))
			{
				expect_error(tok.line, tok.col, EXPECT_ONE(I_value), tok.token, tok.int_value);
				diag_panic = 1;
				break;
			}
			next = minus ? -tok.int_value : tok.int_value;
			tok = scan();
		}
		if (next > INT_MAX || ordinary_name_in_use(name) ||
			!declare_enum_constant(name, static_cast<int>(next)))
		{
			diag_error(position.line, position.col, E308_BAD_TYPE, "枚举值超出范围或名称 '%s' 重复", name.c_str());
			diag_panic = 1;
			break;
		}
		next++;
		if (tok.token != COMMA)
			break;
		tok = scan();
	} while (tok.token != R_big_bracket);
	if (!diag_panic)
		R_big();
	return P_INT;
}

static void typedef_declaration(void)
{
	const token start = tok;
	tok = scan();
	const int base = type_keyword();
	if (diag_panic)
		return;
	if (base < 0)
	{
		diag_error(start.line, start.col, E308_BAD_TYPE, "typedef 需要已知类型");
		diag_panic = 1;
		return;
	}
	const int type = pointer_suffix(base);
	if (tok.token != INT_ident)
	{
		ident();
		return;
	}
	const std::string name = buffer;
	tok = scan();
	if (ordinary_name_in_use(name) || !declare_type_alias(name, type))
	{
		diag_error(start.line, start.col, E301_DUPLICATE, "类型别名 '%s' 已存在", name.c_str());
		diag_panic = 1;
		return;
	}
	semi();
}

// Declare each object separately so pointers and arrays bind to their own identifier.
static Ast_node* object_list(int base, int type, std::string name, int line, int col, bool global)
{
	Ast_node* result = nullptr;
	for (;;)
	{
		const bool duplicate = global ? ordinary_name_in_use(name) : find_local(name.c_str()) >= 0;
		if (duplicate || !type_size(type))
		{
			if (!global && duplicate)
				diag_error(line, col, E301_DUPLICATE, "变量 '%s' 在本函数内重复定义", name.c_str());
			else
				diag_error(line, col, duplicate ? E301_DUPLICATE : E308_BAD_TYPE,
					"对象 '%s' 的声明无效或重复", name.c_str());
			diag_panic = 1;
			break;
		}
		const int count = array_count(type);
		if (diag_panic)
			break;
		if (global)
		{
			const int id = add_new_sym(name.c_str(), type);
			Global_sym[id].array_count = count;
			Ast_node* decl = make_leaf(A_global_decl, id, line, col);
			result = result ? make_node(A_glue, result, nullptr, decl, 0, line, col) : decl;
		}
		else
			add_local(name.c_str(), type, count);
		if (tok.token != COMMA)
		{
			semi();
			break;
		}
		tok = scan();
		type = pointer_suffix(base);
		line = tok.line;
		col = tok.col;
		if (tok.token != INT_ident)
		{
			ident();
			break;
		}
		name = buffer;
		tok = scan();
	}
	return result;
}

void var_declaration(void)
{
	const int line = tok.line, col = tok.col;
	const int base = type_keyword();
	if (diag_panic)
		return;
	const int type = pointer_suffix(base);
	if (tok.token != INT_ident)
	{
		ident();
		return;
	}
	const std::string name = buffer;
	tok = scan();
	object_list(base, type, name, line, col, false);
}

// Named calls and assignments share the same statement entry point.
Ast_node* assignment_statement(void)
{
	Ast_node* target;
	if (tok.token == INT_ident)
	{
		const int line = tok.line, col = tok.col;
		char name[Buf_Max + 1];
		strcpy(name, buffer);
		tok = scan();
		if (tok.token == L_bracket)
			return parse_call(name, line, col, 1);
		target = postfix(resolve_object(name, line, col, true));
	}
	else
		target = prefix();

	if (diag_panic || !target || target->op == A_pre_update || target->op == A_post_update)
		return target;
	switch (target->op)
	{
	case A_local_load:  target->op = A_local_store; break;
	case A_global_load: target->op = A_global_store; break;
	case A_DEREF:       target->op = A_indirect_store; break;
	default:
		diag_error(target->line, target->col, E309_BAD_LVALUE, "赋值左侧必须是可修改的左值");
		diag_panic = 1;
		return target;
	}

	const int line = tok.line, col = tok.col;
	match(assign_op, EXPECT_ONE(assign_op));
	Ast_node* value = Prec_express(0);
	if (!diag_panic && !is_assignable(target->type, value))
	{
		diag_error(line, col, E308_BAD_TYPE, "赋值两侧的类型不兼容");
		diag_panic = 1;
	}
	return make_node(A_assign_op, value, nullptr, target, 0, line, col);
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
	if (!diag_panic && (!left || !is_scalar(left->type)))
	{
		diag_error(tok.line, tok.col, E201_EXPECTED_TOKEN, "if 条件需要整数或指针表达式");
		diag_panic = 1;
		destroy_Ast(left);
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
	if (!diag_panic && (!condition || !is_scalar(condition->type)))
	{
		diag_error(tok.line, tok.col, E201_EXPECTED_TOKEN, "while 条件需要整数或指针表达式");
		diag_panic = 1;
		destroy_Ast(condition);
		return NULL;
	}

	//读取右括号
	R_small();

	Ast_node* stmt;
	stmt = loop_body();
	Ast_node* res = make_node(A_while_op, condition, stmt, NULL, 0, whline, whcol);

	return res;
}

//for 语句保留步进表达式，供 continue 跳转。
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
	if (!diag_panic && (!condition || !is_scalar(condition->type)))
	{
		diag_error(tok.line, tok.col, E201_EXPECTED_TOKEN, "for 条件需要整数或指针表达式");
		diag_panic = 1;
	}
	semi();

	//读取后置条件
	Ast_node* postop_stmt;
	postop_stmt = small_stmt();
	R_small();

	Ast_node* run_stmt = loop_body();
	Ast_node* loop = make_node(A_for, condition, run_stmt, postop_stmt, 0, forline, forcol);
	Ast_node* tree = make_node(A_glue, preop_stmt, nullptr, loop, 0, forline, forcol);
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
	run_stmt = loop_body();

	//读取while (
	match(while_op, EXPECT_ONE(while_op));
	L_small();

	//读取判断条件
	Ast_node *condition;
	condition = Prec_express(0);
	//恐慌态下条件为占位节点，跳过该检查以免误报
	if (!diag_panic && (!condition || !is_scalar(condition->type)))
	{
		diag_error(tok.line, tok.col, E201_EXPECTED_TOKEN, "do-while 条件需要整数或指针表达式");
		diag_panic = 1;
		destroy_Ast(condition);
		return NULL;
	}

	//右括号 ;
	R_small();
	semi();

	Ast_node* tree;
	tree = make_node(A_do, condition, run_stmt, NULL, 0, doline, docol);
	return tree;
}

//正在解析的函数，-1 表示当前不在函数内；return 的类型检查要靠它
static int cur_return_count = 0;

//return 语句；返回类型不是 void 时必须带表达式
Ast_node* return_stmt(void)
{
	int rline = tok.line; int rcol = tok.col;//记录 return 的位置
	match(RETURN, EXPECT_ONE(RETURN));
	if (diag_panic)
		return NULL;
	if (cur_func_id < 0)
	{
		diag_error(rline, rcol, E303_RETURN_MISMATCH, "return 语句只能出现在函数内");
		diag_panic = 1;
		return NULL;
	}
	int ftype = Global_sym[cur_func_id].type;
	//return; 只有 void 函数可以用
	if (tok.token == Semicolon)
	{
		if (ftype != P_VOID)
		{
			diag_error(rline, rcol, E303_RETURN_MISMATCH,
				"函数 '%s' 的返回类型不是 void，return 后需要返回值", Global_sym[cur_func_id].name);
			diag_panic = 1;
			return NULL;
		}
		cur_return_count++;
		return make_only(A_return, NULL, 0, rline, rcol);
	}
	//带返回值的 return
	Ast_node* expr = Prec_express(0);
	if (diag_panic)
		return NULL;
	if (ftype == P_VOID)
	{
		diag_error(rline, rcol, E303_RETURN_MISMATCH,
			"void 函数 '%s' 不能返回值", Global_sym[cur_func_id].name);
		diag_panic = 1;
		return NULL;
	}
	if (!is_assignable(ftype, expr))
	{
		diag_error(rline, rcol, E308_BAD_TYPE, "返回值类型与函数声明不兼容");
		diag_panic = 1;
	}
	cur_return_count++;
	return make_only(A_return, expr, 0, rline, rcol);
}

static Ast_node* statement_list(bool case_body);

static Ast_node* loop_control(bool is_continue)
{
	const token start = tok;
	tok = scan();
	if ((is_continue ? loop_depth : break_depth) == 0)
	{
		diag_error(start.line, start.col, E310_BAD_CONTROL,
			is_continue ? "continue 必须在循环中" : "break 必须在循环或 switch 中");
		diag_panic = 1;
		return nullptr;
	}
	return make_leaf(is_continue ? A_continue : A_break, 0, start.line, start.col);
}

static bool case_constant(const Ast_node* expr, long long& value)
{
	if (!expr)
		return false;
	if (expr->op == A_I_value)
	{
		value = expr->v.int_value;
		return true;
	}
	if (expr->op == A_neg && expr->left_node && expr->left_node->op == A_I_value &&
		expr->left_node->v.int_value != LLONG_MIN)
	{
		value = -expr->left_node->v.int_value;
		return true;
	}
	return false;
}

static Ast_node* switch_statement(void)
{
	const token start = tok;
	tok = scan();
	L_small();
	Ast_node* condition = Prec_express(0);
	Ast_node* result = make_node(A_switch, condition, nullptr, nullptr, 0, start.line, start.col);
	if (!diag_panic && (!condition || !is_integer(condition->type)))
	{
		diag_error(start.line, start.col, E310_BAD_CONTROL, "switch 需要整数表达式");
		diag_panic = 1;
	}
	if (diag_panic)
		return result;
	R_small();
	if (!diag_panic)
		L_big();
	if (diag_panic)
		return result;

	std::set<long long> labels;
	bool saw_default = false;
	Ast_node** tail = &result->right_node;
	++break_depth;
	while (!diag_panic && tok.token != R_big_bracket && tok.token != end)
	{
		const token clause = tok;
		const bool is_default = clause.token == DEFAULT;
		if (clause.token != CASE && !is_default)
		{
			expect_error(clause.line, clause.col, EXPECT_ONE(CASE) | EXPECT_ONE(DEFAULT),
				clause.token, clause.int_value);
			diag_panic = 1;
			break;
		}
		tok = scan();
		long long value = 0;
		if (is_default)
		{
			if (saw_default)
			{
				diag_error(clause.line, clause.col, E310_BAD_CONTROL, "重复的 default");
				diag_panic = 1;
			}
			saw_default = true;
		}
		else
		{
			Ast_node* expression = Prec_express(0);
			const bool constant = case_constant(expression, value);
			destroy_Ast(expression);
			if (!diag_panic && (!constant || !labels.insert(value).second))
			{
				diag_error(clause.line, clause.col, E310_BAD_CONTROL,
					constant ? "重复的 case 值" : "case 需要整数常量");
				diag_panic = 1;
			}
		}
		if (diag_panic)
			break;
		match(COLON, EXPECT_ONE(COLON));
		if (diag_panic)
			break;
		Ast_node* body = statement_list(true);
		*tail = make_only(is_default ? A_default : A_case, body, value, clause.line, clause.col);
		tail = &(*tail)->right_node;
	}
	--break_depth;
	if (!diag_panic)
		R_big();
	return result;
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
	case CHAR:
	case LONG: case STRUCT: case UNION: case ENUM:
		var_declaration();
		tree = NULL;
		break;
	case Semicolon:
		tok = scan();//吞掉孤立的分号，当作空语句，不报错
		tree = NULL;
		break;
	case INT_ident:
		if (find_type_alias(buffer) >= 0 && find_local(buffer) < 0)
		{
			var_declaration();
			return nullptr;
		}
		tree = assignment_statement();
		break;
	case mul_op: case inc_op: case dec_op:
		tree = assignment_statement();
		break;
	case BREAK: return loop_control(false);
	case CONTINUE: return loop_control(true);
	case SWITCH: return switch_statement();
	case RETURN:
		tree = return_stmt();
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

// Parse a brace-delimited body or a case body using the same recovery and semicolon rules.
static Ast_node* statement_list(bool case_body)
{
	Ast_node* left=NULL;
	Ast_node* tree;
	int before_line, before_col, before_token;
	int nested;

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
		if (tok.token == R_big_bracket || (case_body && (tok.token == CASE || tok.token == DEFAULT)))
			return left;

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
			(tree->op == A_print_op || tree->op == A_assign_op ||
			 tree->op == A_return || tree->op == A_call_stmt ||
			 tree->op == A_pre_update || tree->op == A_post_update ||
			 tree->op == A_break || tree->op == A_continue))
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

Ast_node* compound_statement(void)
{
	L_big();
	if (diag_panic)
		return nullptr;
	Ast_node* body = statement_list(false);
	if (tok.token == R_big_bracket)
		R_big();
	return body;
}

//函数返回类型：void / int / char / long
static int parse_type_keyword(void)
{
	int type = type_keyword();
	if (type != -1 || diag_panic)
		return type;
	if (tok.token == void_op)
	{
		match(void_op, EXPECT_ONE(void_op));
		return P_VOID;
	}
	expect_error(tok.line, tok.col, EXPECT_SET_FUNC_START, tok.token, tok.int_value);
	diag_panic = 1;
	return P_VOID;
}

//形参表：'(' 空 | 类型 标识符 (',' ...)* ')'
//形参按声明顺序占前几个栈槽，由序言从 %rdi 等寄存器写入
struct Parameter
{
	std::string name;
	int type;
	int line;
	int col;
};

static bool parse_parameters(std::vector<Parameter>& params, bool& variadic)
{
	L_small();
	if (diag_panic)
		return false;
	if (tok.token == void_op)
	{
		tok = scan();
		if (tok.token == R_bracket)
		{
			tok = scan();
			return true;
		}
	}
	while (tok.token != R_bracket && tok.token != end)
	{
		const int pline = tok.line, pcol = tok.col;
		if (tok.token == ellipsis && !params.empty())
		{
			variadic = true;
			tok = scan();
			break;
		}
		int type = type_keyword();
		if (type == -1)
		{
			expect_error(pline, pcol, EXPECT_BIT(INT) | EXPECT_BIT(CHAR) |
				EXPECT_BIT(LONG) | EXPECT_BIT(R_bracket), tok.token, tok.int_value);
			diag_panic = 1;
			return false;
		}
		type = pointer_suffix(type);
		if (!is_scalar(type))
		{
			diag_error(pline, pcol, E308_BAD_TYPE, "形参必须为标量，复合类型可通过指针传入");
			diag_panic = 1;
			return false;
		}
		std::string name;
		if (tok.token == INT_ident)
		{
			name = buffer;
			tok = scan();
		}
		else if (tok.token != COMMA && tok.token != R_bracket)
		{
			ident();
			return false;
		}

		for (const auto& param : params)
		{
			if (!name.empty() && param.name == name)
			{
				diag_error(pline, pcol, E301_DUPLICATE, "形参 '%s' 重复定义", name.c_str());
				diag_panic = 1;
				return false;
			}
		}
		if (params.size() >= CALL_MAX_ARGS)
		{
			diag_error(pline, pcol, E305_TOO_MANY_PARAMS, "函数最多支持 %d 个形参", CALL_MAX_ARGS);
			diag_panic = 1;
			return false;
		}
		params.push_back({name, type, pline, pcol});
		if (tok.token != COMMA)
			break;
		tok = scan();
		if (tok.token == R_bracket)
		{
			expect_error(tok.line, tok.col, EXPECT_BIT(INT) | EXPECT_BIT(CHAR) |
				EXPECT_BIT(LONG) | EXPECT_BIT(ellipsis), tok.token, tok.int_value);
			diag_panic = 1;
			return false;
		}
	}
	R_small();
	return !diag_panic;
}

static bool same_signature(const symbol_table& symbol, int type,
	const std::vector<Parameter>& params, bool variadic)
{
	if (!symbol.is_func || symbol.type != type || symbol.variadic != variadic ||
		symbol.nparams != static_cast<int>(params.size()))
		return false;
	for (int i = 0; i < symbol.nparams; i++)
		if (symbol.param_types[i] != params[i].type)
			return false;
	return true;
}

//函数定义：返回类型 名字 '(' 形参表? ')' 语句块
//形参与函数体局部变量都进当前函数的局部表，运行时落在栈帧里
Ast_node* function(void)
{
	//读取返回类型
	int vline = tok.line; int vcol = tok.col;//记录返回类型的位置
	if (tok.token == TYPEDEF)
	{
		typedef_declaration();
		return nullptr;
	}
	const bool tag_declaration = tok.token == STRUCT || tok.token == UNION || tok.token == ENUM;
	const int base = parse_type_keyword();
	int type = pointer_suffix(base);
	//函数头不匹配时直接放弃，避免对残留记号连报假错
	if (diag_panic)
		return NULL;

	if (tag_declaration && tok.token == Semicolon)
	{
		tok = scan();
		return nullptr;
	}

	// Serialize a global declaration or a function after consuming its name.
	char name[Buf_Max + 1];
	strcpy(name, buffer);
	ident();
	if (diag_panic)
		return nullptr;
	int id = find_sym(name);
	if (tok.token == L_square || tok.token == Semicolon || tok.token == COMMA)
		return object_list(base, type, name, vline, vcol, true);

	if (type != P_VOID && !is_scalar(type))
	{
		diag_error(vline, vcol, E308_BAD_TYPE, "函数必须返回标量或 void");
		diag_panic = 1;
		return nullptr;
	}
	if (id < 0 && ordinary_name_in_use(name))
	{
		diag_error(vline, vcol, E301_DUPLICATE, "函数名 '%s' 已被占用", name);
		diag_panic = 1;
		return nullptr;
	}
	std::vector<Parameter> params;
	bool variadic = false;
	if (!parse_parameters(params, variadic))
		return nullptr;
	if (id >= 0 && !same_signature(Global_sym[id], type, params, variadic))
	{
		diag_error(vline, vcol, E308_BAD_TYPE, "函数 '%s' 的声明与此前不一致", name);
		diag_panic = 1;
		return nullptr;
	}
	if (id < 0)
		id = add_new_sym(name, type);
	auto& symbol = Global_sym[id];
	symbol.is_func = 1;
	symbol.nparams = static_cast<int>(params.size());
	symbol.variadic = variadic;
	for (int i = 0; i < symbol.nparams; i++)
		symbol.param_types[i] = params[i].type;

	if (tok.token == Semicolon)
	{
		tok = scan();
		return nullptr;
	}
	if (symbol.defined)
	{
		diag_error(vline, vcol, E301_DUPLICATE, "函数 '%s' 重复定义", name);
		diag_panic = 1;
		return nullptr;
	}
	if (variadic)
	{
		diag_error(vline, vcol, E308_BAD_TYPE, "可变参数仅支持外部函数声明");
		diag_panic = 1;
		return nullptr;
	}

	reset_locals();
	for (const auto& param : params)
	{
		if (param.name.empty())
		{
			diag_error(param.line, param.col, E201_EXPECTED_TOKEN, "函数定义中的形参需要名称");
			diag_panic = 1;
			return nullptr;
		}
		add_local(param.name.c_str(), param.type);
	}
	symbol.defined = true;
	symbol.end_label = label++;
	cur_func_id = id;
	cur_return_count = 0;

	//读取函数内容
	Ast_node* tree = NULL;
	if (!diag_panic)
		tree = compound_statement();

	//非 void 函数至少要有一条 return，否则调用方读到的是未定义值
	if (!diag_panic && type != P_VOID && cur_return_count == 0)
		diag_error(vline, vcol, E303_RETURN_MISMATCH,
			"函数 '%s' 的返回类型不是 void，但函数体内没有 return 语句", symbol.name);

	symbol.frame_size = L_frame_size;
	cur_func_id = -1;

	tree = make_only(A_func, tree, id, vline, vcol);
	return tree;
}