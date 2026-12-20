#include<stdio.h>
#include<stdbool.h>
#include<stdlib.h>

#include"data.h"
#include"types.h"
#include<string>

static bool register_busy[4];
static const char* register_list[] = { "%r8","%r9","%r10" ,"%r11" };
static const char* dregister_list[] = { "%r8d","%r9d","%r10d" ,"%r11d" };
static const char* bregister_list[] = { "%r8b","%r9b","%r10b" ,"%r11b" };

//调用过程中已压栈的字节数：栈帧本身按 16 字节对齐，只有 push 会破坏对齐
//嵌套调用（实参里再调用）时，外层压着的实参也算在内
static int stack_bytes;

//分配一个寄存器
int alloc_reg(void)
{
	for (int i = 0; i < 4; i++)
	{
		if (!register_busy[i])
		{
			register_busy[i] = true;
			return i;
		}
	}
	fprintf(stderr, "error:当前已无寄存器可分配\n");
	exit(1);
}

//回收一个寄存器
void free_reg(int reg_name)
{
	register_busy[reg_name] = false;
}

//回收所有的寄存器
void free_all_reg(void)
{
	for (int i = 0; i < 4; i++)
	{
		register_busy[i] = false;
	}
}
//加法
int cg_add(int left_reg, int right_reg)
{
	//输出代码
	fprintf(Out_file, "\taddq\t%s,%s\n", register_list[left_reg], register_list[right_reg]);
	//释放第一个寄存器，返回第二个寄存器
	free_reg(left_reg);
	return right_reg;
}

//减法
int cg_sub(int left_reg, int right_reg)
{
	//输出代码
	fprintf(Out_file, "\tsubq\t%s,%s\n", register_list[right_reg], register_list[left_reg]);
	//释放第二个寄存器，返回第一个寄存器
	free_reg(right_reg);
	return left_reg;
}
//乘法
int cg_mul(int left_reg, int right_reg)
{
	//输出代码
	fprintf(Out_file, "\timulq\t%s,%s\n", register_list[left_reg], register_list[right_reg]);
	//释放第一个寄存器，返回第二个寄存器
	free_reg(left_reg);
	return right_reg;
}
//除法
int cg_div(int left_reg, int right_reg)
{
	//除数放在%rax寄存器里面
	fprintf(Out_file, "\tmovq\t%s,%%rax\n", register_list[left_reg]);
	//再将%rax扩展成128位，即%rdx:%rax	
	fprintf(Out_file, "\tcqo\n");
	//%rdx:%rax除以right_reg中的除数
	fprintf(Out_file, "\tidivq\t%s\n", register_list[right_reg]);
	//商在%rax，余数在%rdx
	//再把商拷贝回去
	fprintf(Out_file, "\tmovq\t%%rax,%s\n", register_list[left_reg]);
	//释放另一个寄存器
	free_reg(right_reg);
	
	return left_reg;
}
//整数赋值
int cg_int(long long value)
{
	//先由寄存器分配得到一个寄存器
	int reg = alloc_reg();

	//输出代码；常量按 64 位输出，long 字面量才不会被截断
	fprintf(Out_file, "\tmovq\t$%" CWJ_I64 ",%s\n", value, register_list[reg]);
	
	//再返回这个已经赋值后的寄存器名称
	return reg;
}

//按类型宽度把内存里的值读进 64 位寄存器
//1 字节用 movzbq 零扩展，char 按无符号字节处理
//4 字节用 movslq 符号扩展，int 是带符号类型，负值不能变成大正数
//8 字节与指针用 movq
static void cg_load_mem(const char* addr, int type, int reg)
{
	switch (type_size(type))
	{
	case 1:
		fprintf(Out_file, "\tmovzbq\t%s, %s\n", addr, register_list[reg]);
		break;
	case 4:
		fprintf(Out_file, "\tmovslq\t%s, %s\n", addr, register_list[reg]);
		break;
	default:
		fprintf(Out_file, "\tmovq\t%s, %s\n", addr, register_list[reg]);
		break;
	}
}

//按类型宽度把寄存器写回内存，窄类型由 movb / movl 自动截断
static void cg_store_mem(int reg, const char* addr, int type)
{
	switch (type_size(type))
	{
	case 1:
		fprintf(Out_file, "\tmovb\t%s, %s\n", bregister_list[reg], addr);
		break;
	case 4:
		fprintf(Out_file, "\tmovl\t%s, %s\n", dregister_list[reg], addr);
		break;
	default:
		fprintf(Out_file, "\tmovq\t%s, %s\n", register_list[reg], addr);
		break;
	}
}

//加载局部变量
int cg_loadlocal(int offset, int type)
{
	char addr[32];
	int reg = alloc_reg();

	snprintf(addr, sizeof(addr), "%d(%%rbp)", offset);
	cg_load_mem(addr, type, reg);
	return reg;
}

//把值存入局部变量
int cg_storelocal(int reg, int offset, int type)
{
	char addr[32];

	snprintf(addr, sizeof(addr), "%d(%%rbp)", offset);
	cg_store_mem(reg, addr, type);
	return reg;
}

//取局部变量的地址：栈槽本身就是地址，直接算出来
int cg_address(int offset)
{
	int reg = alloc_reg();

	fprintf(Out_file, "\tleaq\t%d(%%rbp), %s\n", offset, register_list[reg]);
	return reg;
}

//解引用：按被指向类型的宽度，把寄存器里的地址处的内容读回同一个寄存器
int cg_deref(int reg, int type)
{
	char addr[16];

	snprintf(addr, sizeof(addr), "(%s)", register_list[reg]);
	cg_load_mem(addr, type, reg);
	return reg;
}

int cg_string_address(const std::string& bytes, int id)
{
	fprintf(Out_file, "\t.pushsection\t.rodata\n.Lcwj_str%d:\n", id);
	for (unsigned char byte : bytes)
		fprintf(Out_file, "\t.byte\t%u\n", static_cast<unsigned int>(byte));
	fprintf(Out_file, "\t.byte\t0\n\t.popsection\n");
	int reg = alloc_reg();
	fprintf(Out_file, "\tleaq\t.Lcwj_str%d(%%rip), %s\n", id, register_list[reg]);
	return reg;
}

int cg_global_address(const char* name)
{
	int reg = alloc_reg();
	fprintf(Out_file, "\tleaq\t%s(%%rip), %s\n", name, register_list[reg]);
	return reg;
}

int cg_loadglobal(const char* name, int type)
{
	char addr[Buf_Max + 16];
	snprintf(addr, sizeof(addr), "%s(%%rip)", name);
	int reg = alloc_reg();
	cg_load_mem(addr, type, reg);
	return reg;
}

int cg_storeglobal(int reg, const char* name, int type)
{
	char addr[Buf_Max + 16];
	snprintf(addr, sizeof(addr), "%s(%%rip)", name);
	cg_store_mem(reg, addr, type);
	return reg;
}

int cg_store_indirect(int value, int address, int type)
{
	char addr[16];
	snprintf(addr, sizeof(addr), "(%s)", register_list[address]);
	cg_store_mem(value, addr, type);
	free_reg(address);
	return value;
}

int cg_bitwise(int op, int left, int right, int type)
{
	switch (op)
	{
	case A_rem:
		fprintf(Out_file, "\tmovq\t%s,%%rax\n\tcqo\n\tidivq\t%s\n\tmovq\t%%rdx,%s\n",
			register_list[left], register_list[right], register_list[left]);
		break;
	case A_shl: case A_shr:
		fprintf(Out_file, "\tmovb\t%s,%%cl\n", bregister_list[right]);
		if (type == P_INT)
			fprintf(Out_file, "\t%sl\t%%cl,%s\n\tmovslq\t%s,%s\n",
				op == A_shl ? "sal" : "sar", dregister_list[left], dregister_list[left], register_list[left]);
		else
			fprintf(Out_file, "\t%sq\t%%cl,%s\n", op == A_shl ? "sal" : "sar", register_list[left]);
		break;
	default:
		const char* instruction = op == A_bitand ? "andq" : op == A_bitor ? "orq" : "xorq";
		fprintf(Out_file, "\t%s\t%s,%s\n", instruction, register_list[right], register_list[left]);
	}
	free_reg(right);
	return left;
}

int cg_unary(int op, int reg)
{
	if (op == A_neg || op == A_invert)
		fprintf(Out_file, "\t%s\t%s\n", op == A_neg ? "negq" : "notq", register_list[reg]);
	else
		fprintf(Out_file, "\ttestq\t%s,%s\n\t%s\t%s\n\tmovzbq\t%s,%s\n",
			register_list[reg], register_list[reg], op == A_not ? "sete" : "setne",
			bregister_list[reg], bregister_list[reg], register_list[reg]);
	return reg;
}

void cg_jump_if(int reg, bool when_true, int target)
{
	fprintf(Out_file, "\ttestq\t%s,%s\n\t%s\tL%d\n",
		register_list[reg], register_list[reg], when_true ? "jne" : "je", target);
}

void cg_case_jump(int reg, long long value, int target)
{
	int literal = cg_int(value);
	fprintf(Out_file, "\tcmpq\t%s,%s\n\tje\tL%d\n",
		register_list[literal], register_list[reg], target);
	free_reg(literal);
}

void cg_move(int src, int dest)
{
	fprintf(Out_file, "\tmovq\t%s,%s\n", register_list[src], register_list[dest]);
}

int cg_update_at(int address, int type, int step, bool pre)
{
	int value = alloc_reg();
	char operand[16];
	snprintf(operand, sizeof(operand), "(%s)", register_list[address]);
	if (!pre)
		cg_load_mem(operand, type, value);
	int size = type_size(type);
	fprintf(Out_file, "\tadd%c\t$%d,%s\n", size == 1 ? 'b' : size == 4 ? 'l' : 'q', step, operand);
	if (pre)
		cg_load_mem(operand, type, value);
	free_reg(address);
	return value;
}

int cg_offset(int reg, int bytes)
{
	if (bytes)
		fprintf(Out_file, "\taddq\t$%d,%s\n", bytes, register_list[reg]);
	return reg;
}

int cg_scale(int reg, int size)
{
	fprintf(Out_file, "\timulq\t$%d,%s\n", size, register_list[reg]);
	return reg;
}

void cg_global(const char* name, int type, int count)
{
	int width = type_size(type);
	fprintf(Out_file, "\t.comm\t%s,%d,%d\n", name, width * (count ? count : 1), type_alignment(type));
}

//System V 的前六个整型参数寄存器
static const char* arg_reg_list[] = { "%rdi", "%rsi", "%rdx", "%rcx", "%r8", "%r9" };
static const char* darg_reg_list[] = { "%edi", "%esi", "%edx", "%ecx", "%r8d", "%r9d" };
static const char* barg_reg_list[] = { "%dil", "%sil", "%dl", "%cl", "%r8b", "%r9b" };

//把寄存器的值压栈，随后释放该寄存器
void cg_push_reg(int reg)
{
	fprintf(Out_file, "\tpushq\t%s\n", register_list[reg]);
	stack_bytes += 8;
	free_reg(reg);
}

// Set up extra register or stack arguments while keeping the existing
// left-to-right evaluation order and preserving live expression registers.
static void cg_call_extended(const char* name, int nargs, bool variadic)
{
	const int reg_args = nargs < 6 ? nargs : 6;
	const int stack_args = nargs - reg_args;
	int saved[4], nsaved = 0;
	for (int i = 0; i < 4; i++)
		if (register_busy[i])
			saved[nsaved++] = i;
	int space = (stack_args + nsaved) * 8;
	if ((stack_bytes + space) % 16)
		space += 8;
	if (space)
		fprintf(Out_file, "\tsubq\t$%d, %%rsp\n", space);

	for (int i = 0; i < nsaved; i++)
		fprintf(Out_file, "\tmovq\t%s, %d(%%rsp)\n", register_list[saved[i]], (stack_args + i) * 8);
	for (int i = 0; i < stack_args; i++)
	{
		fprintf(Out_file, "\tmovq\t%d(%%rsp), %%rax\n", space + (stack_args - 1 - i) * 8);
		fprintf(Out_file, "\tmovq\t%%rax, %d(%%rsp)\n", i * 8);
	}
	for (int i = 0; i < reg_args; i++)
		fprintf(Out_file, "\tmovq\t%d(%%rsp), %s\n", space + (nargs - 1 - i) * 8, arg_reg_list[i]);
	if (variadic)
		fprintf(Out_file, "\txorl\t%%eax, %%eax\n");
	fprintf(Out_file, "\tcall\t%s\n", name);

	for (int i = 0; i < nsaved; i++)
		fprintf(Out_file, "\tmovq\t%d(%%rsp), %s\n", (stack_args + i) * 8, register_list[saved[i]]);
	if (space + nargs * 8)
		fprintf(Out_file, "\taddq\t$%d, %%rsp\n", space + nargs * 8);
	stack_bytes -= nargs * 8;
}

//调用函数：实参已按从左到右的顺序压栈
//先把栈里的实参弹到参数寄存器，再保存外层正在使用的寄存器，调用返回后恢复
int cg_call(const char* name, int nargs, int ret_type, bool variadic)
{
	if (nargs > 4 || variadic)
		cg_call_extended(name, nargs, variadic);
	else
	{
		int saved[4];
		int nsaved = 0;
		int pad = 0;
		int i;

		//栈顶是最后一个实参，逆序弹到对应的参数寄存器
		for (i = nargs - 1; i >= 0; i--)
		{
			fprintf(Out_file, "\tpopq\t%s\n", arg_reg_list[i]);
			stack_bytes -= 8;
		}

		//被调函数可以随意使用 %r8-%r11，外层表达式的中间值要先存起来
		for (i = 0; i < 4; i++)
		{
			if (register_busy[i])
			{
				saved[nsaved++] = i;
				fprintf(Out_file, "\tpushq\t%s\n", register_list[i]);
				stack_bytes += 8;
			}
		}
		//调用点要求 16 字节对齐；已压栈字节数为奇数个 8 字节时补一格
		if (stack_bytes % 16 != 0)
		{
			fprintf(Out_file, "\tsubq\t$8, %%rsp\n");
			stack_bytes += 8;
			pad = 1;
		}

		fprintf(Out_file, "\tcall\t%s\n", name);

		//补位压在保存寄存器之后，恢复必须反序：先撤补位，再弹出寄存器
		//顺序颠倒会让 popq 拿到补位的空闲栈内容，真正的中间值被 addq 丢掉
		if (pad)
		{
			fprintf(Out_file, "\taddq\t$8, %%rsp\n");
			stack_bytes -= 8;
		}
		//恢复外层寄存器的内容
		for (i = nsaved - 1; i >= 0; i--)
		{
			fprintf(Out_file, "\tpopq\t%s\n", register_list[saved[i]]);
			stack_bytes -= 8;
		}

	}

	//返回值在 %rax；窄类型只保证低 8 位或低 32 位有效
	//char 零扩展，int 符号扩展，否则返回负值会被当成大正数
	int dest = alloc_reg();
	switch (type_size(ret_type))
	{
	case 1:
		fprintf(Out_file, "\tmovzbl\t%%al, %s\n", dregister_list[dest]);
		break;
	case 4:
		fprintf(Out_file, "\tmovslq\t%%eax, %s\n", register_list[dest]);
		break;
	default:
		fprintf(Out_file, "\tmovq\t%%rax, %s\n", register_list[dest]);
		break;
	}
	return dest;
}

//return：把值放进 %rax，再跳到函数末尾
void cg_return_value(int reg, int end_label, int type)
{
	if (reg >= 0)
	{
		switch (type_size(type))
		{
		case 1:
			fprintf(Out_file, "\tmovzbl\t%s, %%eax\n", bregister_list[reg]);
			break;
		case 4:
			fprintf(Out_file, "\tmovl\t%s, %%eax\n", dregister_list[reg]);
			break;
		default:
			fprintf(Out_file, "\tmovq\t%s, %%rax\n", register_list[reg]);
			break;
		}
	}
	fprintf(Out_file, "\tjmp\tL%d\n", end_label);
	free_all_reg();
}

//函数序言：开栈帧
void cg_fun_frame(int size)
{
	if (size > 0)
		fprintf(Out_file, "\tsubq\t$%d, %%rsp\n", size);
}

//把第 index 个形参从参数寄存器写进它的栈槽，宽度由形参类型决定
void cg_store_param(int index, int offset, int type)
{
	char addr[32];

	snprintf(addr, sizeof(addr), "%d(%%rbp)", offset);
	if (index >= 6)
	{
		fprintf(Out_file, "\tmovq\t%d(%%rbp), %%rax\n", 16 + (index - 6) * 8);
		const int size = type_size(type);
		fprintf(Out_file, "\tmov%c\t%s, %s\n", size == 1 ? 'b' : size == 4 ? 'l' : 'q',
			size == 1 ? "%al" : size == 4 ? "%eax" : "%rax", addr);
		return;
	}
	switch (type_size(type))
	{
	case 1:
		fprintf(Out_file, "\tmovb\t%s, %s\n", barg_reg_list[index], addr);
		break;
	case 4:
		fprintf(Out_file, "\tmovl\t%s, %s\n", darg_reg_list[index], addr);
		break;
	default:
		fprintf(Out_file, "\tmovq\t%s, %s\n", arg_reg_list[index], addr);
		break;
	}
}


//操作符
const char* compare_list[] = { "sete","setne","setg","setge","setl","setle" };

//由于汇编代码，在比较时只处理低八位，但是我们最后读取的时候是观察所有位数的，
//因此，我们需要将高56位，全部置0，所以，我们在输出比较指令时，需要有置0操作
int cg_compare_and_set(int left_reg, int right_reg, int compare_op)
{
	if (compare_op < A_equal_op || compare_op > A_less_then_or_equal_op)
	{
		fprintf(stderr, "error:非法的标识符\n");
		exit(1);
	}
	fprintf(Out_file, "\tcmpq\t%s, %s\t\n",register_list[right_reg],register_list[left_reg]);
	fprintf(Out_file, "\t%s\t%s\n", compare_list[compare_op-A_equal_op], bregister_list[right_reg]);
	fprintf(Out_file, "\tmovzbq\t%s,%s\n", bregister_list[right_reg], register_list[right_reg]);
	// fprintf(Out_file, "\tandq\t$255,%s\n", register_list[right_reg]);
	free_reg(left_reg);
	return right_reg;
}

// 逻辑运算符 == != > >= < <=
/*
int cg_equal(int left_reg, int right_reg)
{
	return cg_compare(left_reg, right_reg, "sete");
}

int cg_not_equal(int left_reg, int right_reg)
{
	return cg_compare(left_reg, right_reg, "setne");
}
int cg_great_than(int left_reg, int right_reg)
{
	{
		return cg_compare(left_reg, right_reg, "setg");
	}
}
int cg_great_than_equal(int left_reg, int right_reg)
{
	{
		return cg_compare(left_reg, right_reg, "setge");
	}
}
int cg_less_than(int left_reg, int right_reg)
{
	return cg_compare(left_reg, right_reg, "setl");
}
int cg_less_than_equal(int left_reg, int right_reg)
{
	return cg_compare(left_reg, right_reg, "setle");
}
*/

//放置标签
void cg_label(int Label)
{
	fprintf(Out_file, "L%d:\n", Label);
}

//跳转到标签
void cg_jump(int Label)
{
	fprintf(Out_file, "\tjmp\tL%d\n", Label);
}

// 逻辑运算符 == != > >= < <=
//跳转符
const char* IW_jump_operation[] = { "jne","je","jle","jl","jge","jg" };
const char* D_jump_operation[] = { "je","jne","jg","jge","jl","jle" };

//跳转
int cg_compare_and_jump(int compare_op, int left_reg, int right_reg, int label,int upper_op)
{
	//先检查操作符是否正确
	if (compare_op < A_equal_op || compare_op > A_less_then_or_equal_op)
	{
		fprintf(stderr, "error:非法的标识符\n");
		exit(1);
	}
	fprintf(Out_file, "\tcmpq\t%s,%s\n", register_list[right_reg], register_list[left_reg]);
	if (upper_op == A_do)
	{
		
		fprintf(Out_file, "\t%s\tL%d\n", D_jump_operation[compare_op - A_equal_op], label);
	}
	else
	{
		fprintf(Out_file, "\t%s\tL%d\n", IW_jump_operation[compare_op - A_equal_op], label);
	}
	free_all_reg();
	return -1;
}

//前置代码
void cg_preamble()
{
	free_all_reg();
	fputs(
		//声明栈不可执行，否则链接器按可执行栈处理，NX 保护失效
		"\t.section\t.note.GNU-stack,\"\",@progbits\n"
		"\t.text\n"
		".LC0:\n"
		"\t.string\t\"%d\\n\"\n"
		"printint:\n"
		"\tpushq\t%rbp\n"
		"\tmovq\t%rsp, %rbp\n"
		"\tsubq\t$16, %rsp\n"
		"\tmovl\t%edi, -4(%rbp)\n"
		"\tmovl\t-4(%rbp), %eax\n"
		"\tmovl\t%eax, %esi\n"
		"\tleaq	.LC0(%rip), %rdi\n"
		"\tmovl	$0, %eax\n"
		"\tcall	printf@PLT\n"
		"\tnop\n"
		"\tleave\n"
		"\tret\n"
		"\n",
		Out_file);
}

void cg_fun_preamble(const char* name)
{
	//新函数从干净的对齐状态开始
	stack_bytes = 0;
	fprintf(Out_file,
		"\t.text\n"
		"\t.globl\t%s\n"
		"\t.type\t%s,@function\n"
		"%s:\n"
		"\tpushq \t%%rbp\n"
		"\tmovq\t%%rsp,%%rbp\n"
		, name, name, name
	);
}


//输出值
void cg_printint(int reg) 
{
	fprintf(Out_file, "\tmovq\t%s, %%rdi\n", register_list[reg]);
	fprintf(Out_file, "\tcall\tprintint\n");
	free_reg(reg);
}

//后置代码
void cg_postamble()
{
	fputs(
		"\tmovl	$0, %eax\n"
		"\tpopq	%rbp\n"
		"\tret\n",
		Out_file);
}

//函数收尾：非 void 函数保留 %rax 里的返回值，不能被清零
void cg_fun_postamble(int keep_rax)
{
	if (!keep_rax)
		fputs("\tmovl\t$0, %eax\n", Out_file);
	//序言用 subq 开了栈帧，收尾必须先把 %rsp 拨回 %rbp
	//否则 popq 弹出的是局部变量，ret 取到的不是返回地址
	fputs("\tmovq\t%rbp, %rsp\n"
		  "\tpopq\t%rbp\n"
		  "\tret\n"
		, Out_file);
}