#ifndef Sym
#define Sym
#include"token.h"

//符号表条目：函数与局部变量共用一套结构
//函数只用到 type（返回类型）、is_func、nparams、end_label、frame_size
//局部变量只用到 type 与 offset
typedef struct symbol
{
	char* name;
	int type;//变量: P_CHAR/P_INT；函数: 返回类型 P_VOID/P_CHAR/P_INT
	int array_count; // 0 for scalar objects
	int is_func;//1 表示这是函数
	int nparams;//形参个数
	int param_types[CALL_MAX_ARGS];
	bool defined;
	bool variadic;
	int offset;//局部变量相对 %rbp 的偏移，负数
	int end_label;//函数末尾标签，return 跳到这里
	int frame_size;//函数的栈帧大小，16 字节对齐
}symbol_table;

//全局符号表：登记函数和文件作用域对象
int find_sym(const char* name);
int add_new_sym(const char* name, int type);

//局部符号表：每个函数解析时重建，形参排在前面
extern symbol_table Local_sym[];
extern int L_sym_num;
extern int L_frame_size;

//进入新函数时清空局部表与帧偏移
void reset_locals(void);
//查找局部变量，返回下标，未找到返回 -1
int find_local(const char* name);
//登记局部变量并分配栈槽，返回下标
int add_local(const char* name, int type, int count = 0);

//在符号表中找与 name 最相近的已声明名称，没有则返回 NULL
const char* suggest_sym(const char* name);
#endif // 
