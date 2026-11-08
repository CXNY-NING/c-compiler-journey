#ifndef Sym
#define Sym

typedef struct symbol
{
	char* name;
}symbol_table;

//查找一个一个变量在符号表中的位置，在返回对应下标，不在，返回-1
int find_sym(const char* name);

//加入一个新的符号
int add_new_sym(const char* name);

//在符号表中找与 name 最相近的已声明名称，没有则返回 NULL
const char* suggest_sym(const char* name);
#endif // 
