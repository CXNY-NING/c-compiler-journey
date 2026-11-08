#include<stdio.h>
#include<stdlib.h>
#include<errno.h>

#include"data.h"
#include"token.h"
#include"scanner.h"
#include"ast.h"
#include"Parser.h"
#include"cg.h"
#include"stmt.h"
#include"diag.h"
#include<string.h>

int line;
int col;
int Putback;
FILE* Target_file;
// 结束符 end
// 运算符号 + - * / 
// 逻辑运算符 == != > >= < <=
// 值 int常量，int变量
// 标识符 ; print int 赋值符号 { } ( ) if else
const char* tokens_type[] = { "end",
							  "+","-","*","/",
	                          " == "," != "," > "," >= "," < "," <= ",
							  "I_value","INT_ident",
							  ";","print","int","=","{","}","(",")","if","else",
							  "while","for","do","void"};
token tok;
Ast_node* Root;
FILE* Out_file;
const char* out_filename = "out.s";//输出汇编文件名，默认 out.s，可用 -o 覆盖
char buffer[Buf_Max + 1];
symbol_table Global_sym[Gsymnum];
int label;

void init()
{
	line = 1;
	col = 0;
	Putback = '\n';
	label = 1;
}


//打印命令行用法与帮助信息
static void print_usage(const char *prog)
{
	printf("Sub_C 编译器 (基于 acwj 手写的 C 子集编译器)\n");
	printf("用法:\n");
	printf("  %s [-o 输出文件] 输入文件\n", prog);
	printf("  %s --help\n", prog);
	printf("选项:\n");
	printf("  -o <文件>   指定生成的汇编输出文件名 (默认 out.s)\n");
	printf("  -h, --help  显示此帮助信息并退出\n");
}

int main(int argc, char *argv[])
{
	//参数解析：支持 -o 输出文件 与 --help
	const char* infile = NULL;
	int i;
	for (i = 1; i < argc; i++)
	{
		if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0)
		{
			print_usage(argv[0]);
			return 0;
		}
		else if (strcmp(argv[i], "-o") == 0)
		{
			if (i + 1 >= argc)
			{
				diag_fatal(0, 0, E202_USAGE, "选项 -o 需要一个输出文件名作为其后参数");
			}
			out_filename = argv[++i];
		}
		else if (argv[i][0] == '-')
		{
			diag_fatal(0, 0, E202_USAGE, "未知选项: %s", argv[i]);
		}
		else
		{
			if (infile != NULL)
			{
				diag_fatal(0, 0, E202_USAGE, "多余的输入文件: %s (已指定 %s)", argv[i], infile);
			}
			infile = argv[i];
		}
	}

	if (infile == NULL)
	{
		diag_fatal(0, 0, E202_USAGE, "缺少输入文件，用法: %s [-o 输出文件] 输入文件", argv[0]);
	}

	init();
	diag_set_file(infile);
	diag_load_source(infile);

	//输入文本信息位置检测
	Target_file = fopen(infile, "r");
	if (Target_file == NULL)
	{
		diag_fatal(0, 0, E202_USAGE, "无法打开文件: %s: %s", infile, strerror(errno));
	}
	fclose(Target_file);
/*
	//重新打开文件
	Target_file = fopen(argv[1], "r");
	//建立语法分析树
	tok = scan();
	Root = build_Ast();
	fclose(Target_file);

	//计算对应的值
	printf("第一种语法树：其表达式的值为：%d\n",InterpretAst(Root));
	//释放树的内存占用
	destroy_Ast(Root);

	//重新打开文件
	Target_file = fopen(argv[1], "r");
	//建立语法分析树
	tok = scan();
	Root = add_express();
	fclose(Target_file);

	//计算对应的值
	printf("第二种语法树：其表达式的值为：%d\n", InterpretAst(Root));
	//释放树的内存占用
	destroy_Ast(Root);

	//重新打开文件
	Target_file = fopen(argv[1], "r");
	//建立语法分析树
	tok = scan();
	Root =Prec_express(0);
	fclose(Target_file);

	//计算对应的值
	printf("正确语法树：其表达式的值为：%d\n", InterpretAst(Root));

	//翻译成汇编代码
	Out_file = fopen("output", "w");
	if (!Out_file)
	{
		fprintf(stderr, "error:不正确的输出地址\n");
		exit(1);
	}
	general_code(Root);
	printf("汇编代码已翻译完成\n");
	//释放树的内存占用
	destroy_Ast(Root);
*/


	//重新打开文件
	Target_file = fopen(infile, "r");
	init();
	tok = scan();
	//翻译成汇编代码
	Out_file = fopen(out_filename, "wb");
	if (!Out_file)
	{
		diag_fatal(0, 0, E202_USAGE, "无法打开输出文件: %s: %s", out_filename, strerror(errno));
	}
	gen_preamble();
	while (tok.token != end)
	{
		Root = function();
		//出现过错误则停止解析与生成，交给「有错不输出汇编」统一处理
		if (diag_had_error)
			break;
		gen_ast(Root);
	}
	//出现过 error 及以上诊断的，不产出可用的汇编文件
	if (diag_had_error)
	{
		fclose(Out_file);
		remove(out_filename);
		fprintf(stderr, "编译因错误未完成，未生成汇编文件 %s\n", out_filename);
		if (diag_error_limited)
			fprintf(stderr, "共报告 %d 条错误，另有 %d 条因达到上限未显示\n",
					DIAG_MAX_ERRORS, diag_suppressed_errors);
		destroy_Ast(Root);
		return 1;
	}
	printf("汇编代码已翻译完成\n");
	fclose(Out_file);
	destroy_Ast(Root);
	return 0;
}
