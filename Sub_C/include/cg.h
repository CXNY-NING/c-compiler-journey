#ifndef cg
#define cg

//加法
int cg_add(int left_reg, int right_reg);
//减法
int cg_sub(int left_reg, int right_reg);
//乘法
int cg_mul(int left_reg, int right_reg);
//除法
int cg_div(int left_reg, int right_reg);
//整数赋值
int cg_int(long long value);
//回收所有的寄存器
void free_all_reg(void);
//回收单个寄存器
void free_reg(int reg_name);

//加载局部变量，offset 为相对 %rbp 的偏移，type 决定取字节数
int cg_loadlocal(int offset, int type);

//把值存入局部变量，type 决定写入宽度
int cg_storelocal(int reg, int offset, int type);

//取局部变量的地址，返回存放地址的新寄存器
int cg_address(int offset);

//解引用：按被指向类型的宽度读出寄存器所指地址的内容
int cg_deref(int reg, int type);
int cg_global_address(const char* name);
int cg_string_address(const std::string& bytes, int id);
int cg_loadglobal(const char* name, int type);
int cg_storeglobal(int reg, const char* name, int type);
int cg_store_indirect(int value, int address, int type);
int cg_scale(int reg, int size);
int cg_offset(int reg, int bytes);
int cg_bitwise(int op, int left, int right, int type);
int cg_unary(int op, int reg);
void cg_jump_if(int reg, bool when_true, int label);
void cg_case_jump(int reg, long long value, int label);
void cg_move(int src, int dest);
int cg_update_at(int address, int type, int step, bool pre);
void cg_global(const char* name, int type, int count);

//把寄存器的值压栈，调用前压入实参用
void cg_push_reg(int reg);

//调用函数：实参已按顺序压栈，ret_type 决定从 %rax 取几字节
int cg_call(const char* name, int nargs, int ret_type, bool variadic);

//return：值放入 %rax 后跳到函数末尾标签，reg 为 -1 表示 return;
//type 为函数返回类型，决定写入 %rax 的宽度
void cg_return_value(int reg, int end_label, int type);

//函数序言：按帧大小开栈，并把 %rdi 等寄存器里的形参写进栈槽
void cg_fun_frame(int size);
void cg_store_param(int index, int offset, int type);

// 逻辑运算符 == != > >= < <=
/*
int cg_equal(int left_reg, int right_reg);
int cg_not_equal(int left_reg, int right_reg);
int cg_great_than(int left_reg, int right_reg);
int cg_great_than_equal(int left_reg, int right_reg);
int cg_less_than(int left_reg, int right_reg);
int cg_less_than_equal(int left_reg, int right_reg);

int gen_equal(int left_reg, int right_reg);
int gen_not_equal(int left_reg, int right_reg);
int gen_less_than(int left_reg, int right_reg);
int gen_great_than_equal(int left_reg, int right_reg);
int gen_less_than(int left_reg, int right_reg);
int gen_less_than_equal(int left_reg, int right_reg);
*/
//if语法树的翻译
int get_if_ast(Ast_node* root);

//while语法树的翻译
int get_while_ast(Ast_node* root);

//do-while ast的翻译
int get_do_ast(Ast_node* root);

//函数定义：先开栈帧、存形参，再翻译函数体，最后放末尾标签
int get_func_ast(Ast_node* root);

//跳转
int cg_compare_and_jump(int compare_op, int left_reg, int right_reg, int label, int upper_op);

//放置标签
void cg_label(int Label);

//跳转到标签
void cg_jump(int Label);

int cg_compare_and_set(int left_reg, int right_reg, int compare_op);

//语句
void statements(void);

void gen_preamble(void);
//前置代码
void cg_preamble(void);
void cg_fun_preamble(const char* name);
void gen_printint(int reg);
//输出代码
void cg_printint(int reg);

void gen_postamble(void);
//后置代码
void cg_postamble(void);
void cg_fun_postamble(int keep_rax);
void gen_free_all_reg(void);

void free_all_reg(void);

int gen_ast(Ast_node* root);

//生成汇编代码
void general_code(Ast_node* root);
#endif // !cg
