#include"token.h"
#include"data.h"
#include"diag.h"
#include"expect.h"
#include<ctype.h>
#include<string.h>
#include<stdlib.h>
#include<set>
#include<string>
#include<climits>

static bool reading_preprocessed_input;
static std::set<std::string> source_paths;

void scan_preprocessed_input(void)
{
	reading_preprocessed_input = true;
}

static void scan_line_marker(void)
{
	std::string text;
	for (int ch = fgetc(Target_file); ch != EOF && ch != '\n'; ch = fgetc(Target_file))
		text.push_back(static_cast<char>(ch));
	char* rest = nullptr;
	const long target = strtol(text.c_str(), &rest, 10);
	while (*rest == ' ' || *rest == '\t')
		++rest;
	if (*rest != '"' || target < 0 || target > INT_MAX)
		diag_fatal(line, col, E100_UNEXPECTED_CHAR, "预处理输出的行号标记无效");
	std::string filename;
	for (++rest; *rest && *rest != '"'; ++rest)
	{
		if (*rest == '\\' && rest[1])
			++rest;
		filename.push_back(*rest);
	}
	if (*rest != '"')
		diag_fatal(line, col, E100_UNEXPECTED_CHAR, "预处理输出的文件名标记未闭合");
	line = static_cast<int>(target);
	col = 0;
	if (filename != DIAG_current_file)
	{
		const auto name = source_paths.insert(filename).first;
		diag_set_file(name->c_str());
		diag_load_source(name->c_str());
	}
}

static int next(void)
{
	//临时存储
	int cur;

	//若有多读取的情况，则先读取这个多读的东西
	if (Putback)
	{
		cur = Putback;
		Putback = 0;
		return cur;
	}

	//没有多读的情况，直接从已有的文本中在读取一个字符
	cur = fgetc(Target_file);
	if (cur == '\n')
	{
		//换行：行数加一，列回到行首
		line++;
		col = 0;
	}
	else if (cur == '\r')
	{
		//回车不计入列，等待随后的换行
	}
	else if (cur != EOF)
	{
		// UTF-8 延续字节（10xxxxxx）不计入列，其余每读一个字符列数加一
		// 中文等多字节字符只算 1 列
		if ((cur & 0xC0) != 0x80)
			col++;
	}
	return cur;

}

static void putback(int cur)
{
	Putback = cur;
}

// Filter cpp line markers before tokenization. They mark the next source line.
static int skip(void)
{
	for (;;)
	{
		const int ch = next();
		if (ch == '\n' || ch == '\t' || ch == '\r' || ch == '\f' || ch == ' ')
			continue;
		if (reading_preprocessed_input && ch == '#' && col == 1)
		{
			scan_line_marker();
			continue;
		}
		return ch;
	}
}

//自动计算距离
static int distance(const char str[], char cur)
{
	int len = strlen(str);

	//一个一个比对，找到就返回下标，即数值
	for (int i = 0; i < len; i++)
	{
		if (cur == str[i])
		{
			return i;
		}
	}
	//没找到，则返回-1
	return -1;
}


//检测到数字，自动转化为完整整数
//用 64 位累加，long 字面量才放得下；超出范围的部分自然回绕
static long long scan_int(int cur)
{
	long long value = 0;
	int temp;

	while ((temp=distance("0123456789", cur)) >= 0)
	{
		value = value * 10 + temp;
		cur = next();
	}
	
	putback(cur);
	return value;
}

//检测到英文，自动收集完整的英文单词
static void collect_word(int cur, char* buf, int Max_len)
{
	int i = 0;
	//循环检测，直至不是我们想要的字符
	while (isalpha(cur) || isdigit(cur) || cur == '_')
	{
		//不要超出缓存区(buf_len-1,还要留一个位置给\0)
		if (i < Max_len - 1)
		{
			buf[i] = cur;
			cur = next();
			i++;
		}
		else
		{
			diag_fatal(line, col, E101_NAME_TOO_LONG, "名称过长（超过 %d 个字符）", Max_len - 1);
		}
	}

	//放回多余的字符
	putback(cur);
	//补上\0
	buf[i] = '\0';
}

//判断这段字符是不是我们的标识符
static int compare_keyword(char* buf)
{
	if (strcmp(buf, "struct") == 0) return STRUCT;
	if (strcmp(buf, "union") == 0) return UNION;
	if (strcmp(buf, "enum") == 0) return ENUM;
	if (strcmp(buf, "typedef") == 0) return TYPEDEF;
	if (strcmp(buf, "break") == 0) return BREAK;
	if (strcmp(buf, "continue") == 0) return CONTINUE;
	if (strcmp(buf, "switch") == 0) return SWITCH;
	if (strcmp(buf, "case") == 0) return CASE;
	if (strcmp(buf, "default") == 0) return DEFAULT;
	switch (*buf)
	{
		case 'c':
			if (strcmp(buf, "char") == 0)
			{
				return CHAR;
				break;
			}
		case 'd':
			if (strcmp(buf, "do") == 0)
			{
				return do_op;
				break;
			}
		case 'e':
			if (strcmp(buf, "else") == 0)
			{
				return else_op;
				break;
			}
		case 'f':
			if (strcmp(buf, "for") == 0)
			{
				return for_op;
				break;
			}
		case 'i':
			if (strcmp(buf, "int") == 0)
			{
				return INT;
				break;
			}
			else if (strcmp(buf, "if") == 0)
			{
				return if_op;
				break;
			}
		case 'l':
			if (strcmp(buf, "long") == 0)
			{
				return LONG;
				break;
			}
		case 'p':
			if (strcmp(buf, "print") == 0)
			{
				return print_op;
				break;
			}
		case 'r':
			if (strcmp(buf, "return") == 0)
			{
				return RETURN;
				break;
			}
		case 'v':
			if (strcmp(buf, "void") == 0)
			{
				return void_op;
				break;
			}
		case 'w':
			if (strcmp(buf, "while") == 0)
			{
				return while_op;
				break;
			}
		default:
			return INT_ident;
	}
}

// Read a byte literal, preserving embedded zeros independently of the scratch buffer.
static int literal_byte(int ch, const token& start)
{
	if (ch != '\\')
		return ch;
	switch (next())
	{
	case '0': return '\0';
	case 'a': return '\a';
	case 'b': return '\b';
	case 'f': return '\f';
	case 'n': return '\n';
	case 'r': return '\r';
	case 't': return '\t';
	case 'v': return '\v';
	case '\'': return '\'';
	case '"': return '"';
	case '\\': return '\\';
	default:
		diag_fatal(start.line, start.col, E100_UNEXPECTED_CHAR, "不支持的转义序列");
		return 0;
	}
}

static void scan_literal(int quote, token& t)
{
	int length = 0;
	for (int ch = next(); ch != quote; ch = next())
	{
		if (ch == EOF || ch == '\n' || ch == '\r' || length >= Buf_Max)
		{
			diag_fatal(t.line, t.col, E100_UNEXPECTED_CHAR, "字面量未闭合或过长");
			return;
		}
		buffer[length++] = static_cast<char>(literal_byte(ch, t));
	}
	buffer[length] = '\0';
	t.token = quote == '"' ? STRING_literal : CHAR_literal;
	if (t.token == CHAR_literal && length != 1)
		diag_fatal(t.line, t.col, E100_UNEXPECTED_CHAR, "字符常量必须包含一个字节");
	t.int_value = t.token == CHAR_literal ? static_cast<unsigned char>(buffer[0]) : length;
}

static int paired_token(int second, int combined, int single)
{
	int ch = next();
	if (ch == second)
		return combined;
	putback(ch);
	return single;
}

//读取文本，返回token
token scan(void)
{
	for (;;)
	{
		int cur = skip();
		token temp{};
		temp.line = line;
		temp.col = col;

		//判断符号
		switch (cur)
		{
			case EOF:
				temp.token = end;
				break;
			case '+':
				temp.token = paired_token('+', inc_op, add_op);
				break;
			case '-':
				cur = next();
				if (cur == '-')
					temp.token = dec_op;
				else if (cur == '>')
					temp.token = arrow_op;
				else
				{
					putback(cur);
					temp.token = sub_op;
				}
				break;
			case '*':
				temp.token = mul_op;
				break;
			case '/':
				cur = next();
				if (cur == '/')
				{
					while ((cur = next()) != '\n' && cur != EOF) {}
					continue;
				}
				if (cur == '*')
				{
					int previous = 0;
					while ((cur = next()) != EOF && !(previous == '*' && cur == '/'))
						previous = cur;
					if (cur == EOF)
						diag_fatal(temp.line, temp.col, E100_UNEXPECTED_CHAR, "块注释未闭合");
					continue;
				}
				putback(cur);
				temp.token = div_op;
				break;
			case '&':
				temp.token = paired_token('&', log_and, AMPER);
				break;
			case '"':
			case '\'':
				scan_literal(cur, temp);
				break;
			case '[':
				temp.token = L_square;
				break;
			case ']':
				temp.token = R_square;
				break;
			case ';':
				temp.token = Semicolon;
				break;
			case ',':
				temp.token = COMMA;
				break;
			case '{':
				temp.token = L_big_bracket;
				break;
			case '}':
				temp.token = R_big_bracket;
				break;
			case '(':
				temp.token = L_bracket;
				break;
			case ')':
				temp.token = R_bracket;
				break;
			case '=':
				cur = next();
				//先判断等于逻辑判断符号
				if (cur != '=')
				{
					putback(cur);
					temp.token = assign_op;
				}
				else
				{
					temp.token = equal_op;
				}
			
				break;
			case '>':
				cur = next();
				if (cur == '=')
					temp.token = great_then_or_equal_op;
				else if (cur == '>')
					temp.token = shift_right;
				else
				{
					putback(cur);
					temp.token = great_then_op;
				}
				break;
			case '<':
				cur = next();
				if (cur == '=')
					temp.token = less_then_or_equal_op;
				else if (cur == '<')
					temp.token = shift_left;
				else
				{
					putback(cur);
					temp.token = less_then_op;
				}
				break;
			case '!': temp.token = paired_token('=', not_equal_op, log_not); break;
			case '|': temp.token = paired_token('|', log_or, bit_or); break;
			case '^': temp.token = bit_xor; break;
			case '~': temp.token = invert_op; break;
			case '%': temp.token = remainder_op; break;
			case ':': temp.token = COLON; break;
			case '.':
				cur = next();
				if (cur != '.')
				{
					putback(cur);
					temp.token = dot_op;
				}
				else if (next() == '.')
					temp.token = ellipsis;
				else
					diag_fatal(temp.line, temp.col, E100_UNEXPECTED_CHAR, "两个点组成的记号无效");
				break;
			default:
				//如果是数字，则记录下完整的数字
				if (isdigit(cur))
				{
					temp.token = I_value;
					temp.int_value = scan_int(cur);
					break;
				}
				//如果是英文，我们需要将这一整个英文单词读出来
				else if (isalpha(cur)||cur=='_')
				{
					collect_word(cur, buffer, Buf_Max);
					temp.token=compare_keyword(buffer);
					break;
				}
				//在识别不出来，那就是错误的输入
				temp.token = -1;
				temp.int_value = cur;
		}

		return temp;
	}
}

//读取文本
void scanf_file()
{
	token temp;
	
	do
	{
		temp = scan();
		if (temp.token == -1)
		{
			diag_fatal(temp.line, temp.col, E100_UNEXPECTED_CHAR, "无法识别的字符: '%c'", (int)temp.int_value);
		}
		printf("第%d行: %s ",line, token_display_name(temp.token));
		if (temp.token == I_value)
		{
			printf("%" CWJ_I64, temp.int_value);
		}  
		else if (temp.token == INT_ident)
		{
			printf("%s", buffer);
		}
		printf("\n");
	} while (temp.token != end);
}