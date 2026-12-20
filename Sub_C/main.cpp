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
#include"expect.h"
#include"utf8io.h"
#include <vector>
#ifndef _WIN32
#include <sys/wait.h>
#include <unistd.h>
#endif
#include<string.h>

#ifdef _WIN32
//不引 windows.h：其中的 CHAR、INT、LONG 三个 typedef 与 token.h 的记号枚举重名
extern "C" __declspec(dllimport) int __stdcall SetConsoleOutputCP(unsigned int);
extern "C" __declspec(dllimport) int __stdcall WideCharToMultiByte(
	unsigned int, unsigned long, const unsigned short*, int, char*, int, const char*, int*);

//argv 由系统按 ANSI 代码页给出，含中文的路径到 printf 就是乱码，先转成 UTF-8。
//进程生命周期短，转换结果不回收。
static const char* argv_to_utf8(const char* s)
{
	int n = MultiByteToWideChar(CWJ_ANSI_CODEPAGE, 0, s, -1, NULL, 0);
	if (n <= 0)
		return s;
	unsigned short* w = (unsigned short*)malloc(n * sizeof(unsigned short));
	if (w == NULL)
		return s;
	MultiByteToWideChar(CWJ_ANSI_CODEPAGE, 0, s, -1, w, n);
	int m = WideCharToMultiByte(CWJ_UTF8_CODEPAGE, 0, w, -1, NULL, 0, NULL, NULL);
	if (m <= 0)
	{
		free(w);
		return s;
	}
	char* out = (char*)malloc(m);
	if (out == NULL)
	{
		free(w);
		return s;
	}
	WideCharToMultiByte(CWJ_UTF8_CODEPAGE, 0, w, -1, out, m, NULL, NULL);
	free(w);
	return out;
}
#endif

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
							  ";","print","int","char","long","=","{","}","(",")","if","else",
							  "while","for","do","void","return",",","&"};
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


static FILE* preprocess(const char* filename, const std::vector<const char*>& include_dirs)
{
#ifdef _WIN32
	(void)filename;
	(void)include_dirs;
	diag_fatal(0, 0, E202_USAGE, "--cpp 需要 Linux 或 WSL 中的 GNU cpp");
	return nullptr;
#else
	FILE* output = tmpfile();
	char* path = realpath(filename, nullptr);
	if (!output || !path)
		diag_fatal(0, 0, E202_USAGE, "无法准备预处理: %s", strerror(errno));
	std::vector<const char*> args = {"cpp", "-x", "c", "-nostdinc", "-undef"};
	for (const char* dir : include_dirs)
	{
		args.push_back("-I");
		args.push_back(dir);
	}
	args.push_back(path);
	args.push_back(nullptr);
	const pid_t child = fork();
	if (child == 0)
	{
		if (dup2(fileno(output), STDOUT_FILENO) != -1)
			execvp(args[0], const_cast<char* const*>(args.data()));
		perror("cpp");
		_exit(127);
	}
	int status;
	pid_t finished;
	do
		finished = child > 0 ? waitpid(child, &status, 0) : -1;
	while (finished < 0 && child > 0 && errno == EINTR);
	free(path);
	if (finished != child || child < 0 || !WIFEXITED(status) || WEXITSTATUS(status) != 0)
		diag_fatal(0, 0, E202_USAGE, "外部预处理失败: %s", filename);
	rewind(output);
	scan_preprocessed_input();
	return output;
#endif
}

//打印命令行用法与帮助信息
static void print_usage(const char *prog)
{
	printf("Sub_C 编译器 (基于 acwj 手写的 C 子集编译器)\n");
	printf("用法:\n");
	printf("  %s [-o 输出文件] 输入文件\n", prog);
	printf("  %s --dump-tokens 输入文件\n", prog);
	printf("  %s --help\n", prog);
	printf("选项:\n");
	printf("  -o <文件>       指定生成的汇编输出文件名 (默认 out.s)\n");
	printf("  -S              显式选择汇编输出模式\n");
	printf("  --dump-ast, -T  打印带源码位置的 AST，不生成汇编\n");
	printf("  --cpp [-I 目录] 在 Linux/WSL 上启用 GNU cpp 和可选头文件目录\n");
	printf("  --dump-tokens   只输出记号流（行:列、类型、文本），不生成汇编\n");
	printf("  -h, --help      显示此帮助信息并退出\n");
}

//打印单个记号：行:列、类型名、原文
//整数显示数值，标识符显示名字，运算符与关键字显示记号本身
static void print_token(const token* t)
{
	char value[32];
	const char* name = token_display_name(t->token);
	const char* text;

	if (t->token == I_value || t->token == CHAR_literal)
	{
		snprintf(value, sizeof(value), "%" CWJ_I64, t->int_value);
		text = value;
	}
	else if (t->token == STRING_literal)
	{
		printf("%d:%d\t%s\t\"", t->line, t->col, name);
		for (int i = 0; i < t->int_value; i++)
		{
			const unsigned char ch = static_cast<unsigned char>(buffer[i]);
			if (ch == '"' || ch == '\\')
				printf("\\%c", ch);
			else if (ch < ' ' || ch == 127)
				printf("\\x%02x", static_cast<unsigned int>(ch));
			else
				putchar(ch);
		}
		puts("\"");
		return;
	}
	else if (t->token == INT_ident)
		text = buffer;
	else if (t->token < 0)
		text = "非法字符";
	else if (t->token == end)
		text = "";
	else
		text = name;

	printf("%d:%d\t%s\t%s\n", t->line, t->col, name, text);
}

int main(int argc, char *argv[])
{
#ifdef _WIN32
	//诊断与帮助都是 UTF-8 字节，控制台按 UTF-8 解释才不会乱码
	SetConsoleOutputCP(CWJ_UTF8_CODEPAGE);
	for (int k = 0; k < argc; k++)
		argv[k] = (char*)argv_to_utf8(argv[k]);
#endif

	//参数解析：支持 -o 输出文件、--dump-tokens 与 --help
	const char* infile = NULL;
	int dump_tokens = 0;
	bool dump_tree = false;
	bool use_cpp = false;
	std::vector<const char*> include_dirs;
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
		else if (strcmp(argv[i], "--dump-tokens") == 0)
		{
			dump_tokens = 1;
		}
		else if (strcmp(argv[i], "--dump-ast") == 0 || strcmp(argv[i], "-T") == 0)
			dump_tree = true;
		else if (strcmp(argv[i], "--cpp") == 0)
			use_cpp = true;
		else if (strcmp(argv[i], "-I") == 0)
		{
			if (i + 1 == argc)
				diag_fatal(0, 0, E202_USAGE, "-I 需要一个头文件目录");
			include_dirs.push_back(argv[++i]);
		}
		else if (strcmp(argv[i], "-S") == 0)
			continue;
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

	if (!use_cpp && !include_dirs.empty())
		diag_fatal(0, 0, E202_USAGE, "-I 需要同时启用 --cpp");
	if (dump_tree && dump_tokens)
		diag_fatal(0, 0, E202_USAGE, "只能选择一种转储模式");

	init();
	diag_set_file(infile);
	diag_load_source(infile);

	//输入文本信息位置检测
	Target_file = cwj_fopen(infile, "r");
	if (Target_file == NULL)
	{
		diag_fatal(0, 0, E202_USAGE, "无法打开文件: %s: %s", infile, strerror(errno));
	}
	if (use_cpp)
	{
		fclose(Target_file);
		Target_file = preprocess(infile, include_dirs);
	}
	tok = scan();

	//只输出记号流，不解析也不生成汇编
	if (dump_tokens)
	{
		for (;;)
		{
			print_token(&tok);
			if (tok.token == end)
				break;
			tok = scan();
		}
		fclose(Target_file);
		return 0;
	}

	// Write to an anonymous temporary file until every declaration succeeds.
	if (!dump_tree)
	{
#if defined(_MSC_VER)
		if (tmpfile_s(&Out_file) != 0)
			Out_file = nullptr;
#else
		Out_file = tmpfile();
#endif
		if (!Out_file)
			diag_fatal(0, 0, E202_USAGE, "无法创建汇编临时文件: %s", strerror(errno));
		gen_preamble();
	}
	while (tok.token != end)
	{
		Root = function();
		//出现过错误则停止解析与生成，交给「有错不输出汇编」统一处理
		if (diag_had_error)
			break;
		if (dump_tree)
			dump_ast(Root, stdout);
		else
			gen_ast(Root);
		destroy_Ast(Root);
		Root = nullptr;
	}
	//出现过 error 及以上诊断的，不产出可用的汇编文件
	if (diag_had_error)
	{
		if (Out_file)
			fclose(Out_file);
		fclose(Target_file);
		fprintf(stderr, "编译因错误未完成，未生成汇编文件 %s\n", out_filename);
		if (diag_error_limited)
			fprintf(stderr, "共报告 %d 条错误，另有 %d 条因达到上限未显示\n",
					DIAG_MAX_ERRORS, diag_suppressed_errors);
		destroy_Ast(Root);
		return 1;
	}
	fclose(Target_file);
	if (dump_tree)
		return 0;
	if (fflush(Out_file) != 0 || fseek(Out_file, 0, SEEK_SET) != 0)
		diag_fatal(0, 0, E202_USAGE, "无法读取汇编临时文件: %s", strerror(errno));

	FILE* destination = cwj_fopen(out_filename, "wb");
	if (!destination)
		diag_fatal(0, 0, E202_USAGE, "无法打开输出文件: %s: %s", out_filename, strerror(errno));
	char chunk[8192];
	std::size_t count;
	bool failed = false;
	while ((count = fread(chunk, 1, sizeof(chunk), Out_file)) != 0)
	{
		if (fwrite(chunk, 1, count, destination) != count)
		{
			failed = true;
			break;
		}
	}
	failed = failed || ferror(Out_file);
	fclose(Out_file);
	failed = (fclose(destination) != 0) || failed;
	if (failed)
		diag_fatal(0, 0, E202_USAGE, "无法写入输出文件: %s", out_filename);
	printf("汇编代码已翻译完成\n");
	return 0;
}
