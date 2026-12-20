#include <stdio.h>
#include"sym.h"
#include"token.h"
#include"ast.h"

#ifndef Data
#define Data
extern int line;//确定行数
extern int col;//确定列数
extern int Putback;//取回符号
extern FILE* Target_file;//读取目标文件
extern token tok;
extern Ast_node* Root;
extern FILE* Out_file;//输出文件
#define Buf_Max 512
extern char buffer[Buf_Max + 1];//缓存区
#define Gsymnum 1024
extern symbol_table Global_sym[Gsymnum];
// 符号表已用数量，定义在 symbol.cpp
extern int G_sym_num;
// 局部符号表容量：一个函数的形参加局部变量
#define Lsymnum 256
extern symbol_table Local_sym[Lsymnum];
extern int label;

#endif // !Data
