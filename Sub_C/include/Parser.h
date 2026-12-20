#include"ast.h"

#ifndef Parser
#define Parser
//将token中的类型与ast中的操作数链接起来 token->ast_op
int connect(int tok);

//基本的抽象语法树单元
Ast_node* Primary(void);

//前缀表达式：初等项，或以一元 '*' 解引用、'&' 取地址起手
Ast_node* prefix(void);
Ast_node* resolve_object(const char* name, int line, int col, bool for_store);
Ast_node* postfix(Ast_node* base);
Ast_node* typed_binary(int op, Ast_node* left, Ast_node* right, int line, int col);
bool is_assignable(int target, const Ast_node* value);

//函数调用：名字已读入，当前记号为 '('，as_stmt 非 0 时按语句解析
Ast_node* parse_call(const char* name, int line, int col, int as_stmt);

//建立一个完整的抽象语法树
Ast_node* build_Ast(void);

//完整解释树，再返回答案
int InterpretAst(Ast_node* root);

//加法语句
Ast_node* add_express(void);

//乘法语句
Ast_node* mul_express(void);

//传入一个优先级，通过这个优先级，判断，我们读取的这一部分是高还是低优先级
Ast_node* Prec_express(int low_Prec);

#endif // !Parser

