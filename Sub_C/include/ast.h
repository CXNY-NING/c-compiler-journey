#ifndef Ast
#define Ast
#include <string>
#include <cstdio>

typedef struct Ast_node
{
	int op;//操作 + - * / int semicolon
	struct Ast_node* left_node;//左子树
	struct Ast_node* mid_node;
	struct Ast_node* right_node;//右子树
	int line;//所在行，暂填 0
	int col;//所在列，按字符数计
	int type;//表达式的类型，指针层级编码见 token.h 的 T_* 宏
	union
	{
		long long int_value;//常量值，64 位以容纳 long 字面量
		int id;//符号或局部变量下标
	}v;
}Ast_node;

/*
enum Ast_op_type//+ - * / int semicolon ident = ;
{
	ast_end, int_add, int_sub, int_mul, int_div, int_node, A_sem, A_ident, A_Lident, A_Assign
};
*/


// 运算符号 + - * / 
// 逻辑运算符 == != > >= < <=
// 值 int常量，int变量
// 标识符 ; print int 赋值符号 被赋值的符号 融合节点（为了方便后期if语句的翻译）
// 函数定义、局部变量读写、调用与返回为 M2 新增
enum Ast_op_type
{
	A_add_op=1, A_sub_op, A_mul_op, A_div_op,
	A_equal_op, A_not_equal_op, A_great_then_op, A_great_then_or_equal_op, A_less_then_op, A_less_then_or_equal_op,
	A_I_value, A_INT_ident,
	A_Semicolon, A_print_op, A_INT , A_assign_op, A_Lident,A_glue,A_if,
	A_while_op,A_for,A_do,A_void,
	A_func,//函数定义：v.id 为函数符号下标，left 为函数体
	A_local_load,//读局部变量：v.id 为局部变量下标
	A_local_store,//写局部变量：v.id 为局部变量下标
	A_call,//函数调用：v.id 为函数符号下标，left 为实参链
	A_call_stmt,//调用语句：同 A_call，丢弃返回值
	A_return,//return 语句：left 为返回值表达式，可为空
	A_arg,//实参链：left 为表达式，right 指向下一个
	A_ADDR,//取地址：left 为变量节点，type 为指向该变量类型的指针
	A_global_load, A_global_store, A_global_decl, A_indirect_store, A_SCALE,
	A_string_literal,
	A_bitor, A_bitxor, A_bitand, A_shl, A_shr, A_logor, A_logand, A_rem,
	A_neg, A_invert, A_not, A_pre_update, A_post_update, A_member_offset,
	A_break, A_continue, A_switch, A_case, A_default,
	A_DEREF//解引用：left 为指针表达式，type 为被指向的类型
};


//建立Ast节点（二元）
Ast_node* make_node(int op, Ast_node* left_node, Ast_node* mid_node, Ast_node* right_node, long long value, int line, int col);

//建立Ast节点（零元）
Ast_node* make_leaf(int op, long long value, int line, int col);

//建立Ast节点（一元）
Ast_node* make_only(int op, Ast_node* left, long long value, int line, int col);

//释放Ast
void destroy_Ast(Ast_node* root);
void dump_ast(const Ast_node* root, std::FILE* out, int depth = 0);
int remember_string_literal(const char* data, std::size_t length);
const std::string& string_literal(int id);

#endif // !Ast
