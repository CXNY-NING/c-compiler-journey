#include"ast.h"
#include"token.h"
#include<stdlib.h>
#include<stdio.h>
#include<vector>

static std::vector<std::string> string_literals;

int remember_string_literal(const char* data, std::size_t length)
{
	string_literals.emplace_back(data, length);
	return static_cast<int>(string_literals.size()) - 1;
}

const std::string& string_literal(int id)
{
	return string_literals.at(id);
}


static const char* ast_name(int op)
{
#define AST_NAME(name) case A_##name: return #name
	switch (op)
	{
	AST_NAME(add_op); AST_NAME(sub_op); AST_NAME(mul_op); AST_NAME(div_op);
	AST_NAME(equal_op); AST_NAME(not_equal_op); AST_NAME(great_then_op);
	AST_NAME(great_then_or_equal_op); AST_NAME(less_then_op); AST_NAME(less_then_or_equal_op);
	AST_NAME(I_value); AST_NAME(print_op); AST_NAME(assign_op); AST_NAME(glue);
	AST_NAME(if); AST_NAME(while_op); AST_NAME(for); AST_NAME(do);
	AST_NAME(func); AST_NAME(local_load); AST_NAME(local_store);
	AST_NAME(call); AST_NAME(call_stmt); AST_NAME(return); AST_NAME(arg);
	AST_NAME(ADDR); AST_NAME(DEREF); AST_NAME(global_decl); AST_NAME(global_load);
	AST_NAME(global_store); AST_NAME(indirect_store); AST_NAME(SCALE); AST_NAME(string_literal);
	AST_NAME(bitor); AST_NAME(bitxor); AST_NAME(bitand); AST_NAME(shl); AST_NAME(shr);
	AST_NAME(logor); AST_NAME(logand); AST_NAME(rem); AST_NAME(neg); AST_NAME(invert);
	AST_NAME(not); AST_NAME(pre_update); AST_NAME(post_update); AST_NAME(member_offset);
	AST_NAME(break); AST_NAME(continue); AST_NAME(switch); AST_NAME(case); AST_NAME(default);
	default: return "unknown";
	}
#undef AST_NAME
}

void dump_ast(const Ast_node* root, std::FILE* out, int depth)
{
	if (!root)
		return;
	std::fprintf(out, "%*s%s @%d:%d type=%d", depth * 2, "", ast_name(root->op),
		root->line, root->col, root->type);
	switch (root->op)
	{
	case A_case: case A_I_value: case A_SCALE: case A_pre_update: case A_post_update: case A_member_offset:
		std::fprintf(out, " value=%" CWJ_I64, root->v.int_value);
		break;
	case A_func: case A_call: case A_call_stmt: case A_global_decl:
	case A_global_load: case A_global_store: case A_local_load: case A_local_store:
	case A_string_literal:
		std::fprintf(out, " id=%d", root->v.id);
		break;
	}
	std::fputc('\n', out);
	dump_ast(root->left_node, out, depth + 1);
	dump_ast(root->mid_node, out, depth + 1);
	dump_ast(root->right_node, out, depth + 1);
}

//建立Ast节点（二元）
Ast_node* make_node(int op, Ast_node* left_node, Ast_node* mid_node, Ast_node* right_node, long long value, int line, int col)
{
	Ast_node* temp_ast_node = (Ast_node*)malloc(sizeof(Ast_node));
	if (temp_ast_node == NULL)
	{
		fprintf(stderr, "error:内存不足\n");
		exit(1);
	}

	temp_ast_node->op = op;
	temp_ast_node->left_node = left_node;
	temp_ast_node->mid_node = mid_node;
	temp_ast_node->right_node = right_node;
	temp_ast_node->line = line;//所在行
	temp_ast_node->col = col;//所在列
	temp_ast_node->type = 0;//P_NONE，由构造点按需填写
	temp_ast_node->v.int_value = value;
	return temp_ast_node;
}

//建立Ast节点（零元）
Ast_node* make_leaf(int op, long long value, int line, int col)
{
	return make_node(op, NULL, NULL, NULL, value, line, col);
}

/*
Ast_node* make_leaf(int value)
{
	Ast_node* temp_ast_node = (Ast_node*)malloc(sizeof(Ast_node));
	if (temp_ast_node == NULL)
	{
		fprintf(stderr, "error:内存不足\n");
		exit(1);
	}

	temp_ast_node->op = int_node;
	temp_ast_node->left_node = NULL;
	temp_ast_node->right_node = NULL;
	temp_ast_node->int_value = value;
	return temp_ast_node;
}
*/

//建立Ast节点（一元）
Ast_node* make_only(int op, Ast_node* left, long long value, int line, int col)
{
	return make_node(op, left, NULL, NULL, value, line, col);
}

//释放Ast
void destroy_Ast(Ast_node* root)
{
	if (root == NULL)
		return;
	//先释放左子树
	if (root->left_node!=NULL)
	{
		destroy_Ast(root->left_node);
	}

	//再释放右子树
	if (root->right_node != NULL)
	{
		destroy_Ast(root->right_node);
	}

	//释放中子树
	if (root->mid_node != NULL)
	{
		destroy_Ast(root->mid_node);
	}

	//最后释放当前节点
	free(root);
}