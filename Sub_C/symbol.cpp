#include<stdio.h>
#include<string.h>
#include<stdlib.h>

#include"token.h"
#include"sym.h"
#include"data.h"
#include"types.h"
#include"diag.h"
#include<limits.h>
#include<algorithm>

// 符号表已用数量，全程序唯一一份
int G_sym_num = 0;

// 局部符号表，每个函数解析时重建
symbol_table Local_sym[Lsymnum];
int L_sym_num = 0;
int L_frame_size = 0;

// 平台兼容层（TD-2 构建割裂的修复之一）
// 原先使用的 _strdup 是 MSVC 专有函数；POSIX 的 strdup 在严格标准模式（-std=c++14）
// 下又不被声明。这里自行实现，使源码在 MSVC / MinGW / Linux-GCC 下均可编译。
static char* cwj_strdup(const char* s)
{
	size_t n = strlen(s) + 1;
	char* p = (char*)malloc(n);
	if (p != NULL)
	{
		memcpy(p, s, n);
	}
	return p;
}

//增、删、改、查

//加入一个新的符号
int add_new_sym(const char* name, int type)
{
	//若以前定义过了，直接返回
	int name_point = find_sym(name);
	if (name_point != -1)
	{
		return name_point;
	}
	//有位置，就加入，没有，则报错
	if (G_sym_num < Gsymnum)
	{
		Global_sym[G_sym_num].name = cwj_strdup(name);
		Global_sym[G_sym_num].type = type;
		G_sym_num++;
		return G_sym_num - 1;
	}
	else
	{
		fprintf(stderr, "error:符号表已满，%d行\n", line);
		exit(1);
	}
}

//查找一个一个变量在符号表中的位置，在返回对应下标，不在，返回-1
int find_sym(const char* name)
{
	for (int i = 0; i < G_sym_num; i++)
	{
		if (strcmp(name, Global_sym[i].name)==0)
		{//找到了
			return i;
		}
	}
	return -1;
}

//进入新函数：清空局部符号表与帧大小
void reset_locals(void)
{
	for (int i = 0; i < L_sym_num; i++)
	{
		free(Local_sym[i].name);
		Local_sym[i].name = NULL;
	}
	L_sym_num = 0;
	L_frame_size = 0;
}

//查找局部变量，返回下标，未找到返回 -1
int find_local(const char* name)
{
	for (int i = 0; i < L_sym_num; i++)
	{
		if (strcmp(name, Local_sym[i].name) == 0)
		{
			return i;
		}
	}
	return -1;
}

//登记局部变量并分配栈槽：每个变量占 8 字节，char 也先占满一格
int add_local(const char* name, int type, int count)
{
	if (L_sym_num >= Lsymnum)
	{
		fprintf(stderr, "error:局部符号表已满，%d行\n", line);
		exit(1);
	}
	Local_sym[L_sym_num].name = cwj_strdup(name);
	Local_sym[L_sym_num].type = type;
	Local_sym[L_sym_num].array_count = count;
	static int next_offset;
	if (L_sym_num == 0)
		next_offset = 0;
	const int bytes = type_size(type) * std::max(count, 1);
	const int reserved = (bytes + 7) / 8 * 8;
	if (next_offset > INT_MAX - reserved - 15)
		diag_fatal(line, col, E308_BAD_TYPE, "局部变量的栈帧过大");
	next_offset += reserved;
	Local_sym[L_sym_num].offset = -next_offset;
	Local_sym[L_sym_num].is_func = 0;
	Local_sym[L_sym_num].nparams = 0;
	Local_sym[L_sym_num].end_label = 0;
	Local_sym[L_sym_num].frame_size = 0;
	L_sym_num++;
	//栈帧按 16 字节对齐，保证调用时 %rsp 满足 ABI
	L_frame_size = (next_offset + 15) / 16 * 16;
	return L_sym_num - 1;
}

//计算两个名称的编辑距离
static int edit_distance(const char* a, const char* b)
{
	int la = (int)strlen(a);
	int lb = (int)strlen(b);
	int* prev = (int*)malloc(sizeof(int) * (lb + 1));
	int* cur = (int*)malloc(sizeof(int) * (lb + 1));
	int i, j, r;
	if (!prev || !cur)
	{
		free(prev);
		free(cur);
		return INT_MAX;
	}
	for (j = 0; j <= lb; j++) prev[j] = j;
	for (i = 1; i <= la; i++)
	{
		cur[0] = i;
		for (j = 1; j <= lb; j++)
		{
			int cost = (a[i - 1] == b[j - 1]) ? 0 : 1;
			int del = prev[j] + 1;
			int ins = cur[j - 1] + 1;
			int sub = prev[j - 1] + cost;
			int m = del < ins ? del : ins;
			cur[j] = m < sub ? m : sub;
		}
		for (j = 0; j <= lb; j++) prev[j] = cur[j];
	}
	r = prev[lb];
	free(prev);
	free(cur);
	return r;
}

//在符号表中找编辑距离最近的名称，偏差过大则不给建议
const char* suggest_sym(const char* name)
{
	const char* best = NULL;
	int best_d = INT_MAX;
	int len = (int)strlen(name);
	int max_len;
	int i;
	//先查局部变量，再查全局符号，取编辑距离最近的一个
	for (i = 0; i < L_sym_num; i++)
	{
		const char* cand = Local_sym[i].name;
		int d;
		if (!cand) continue;
		d = edit_distance(name, cand);
		if (d < best_d)
		{
			best_d = d;
			best = cand;
		}
	}
	for (i = 0; i < G_sym_num; i++)
	{
		const char* cand = Global_sym[i].name;
		int d;
		if (!cand) continue;
		d = edit_distance(name, cand);
		if (d < best_d)
		{
			best_d = d;
			best = cand;
		}
	}
	if (!best || best_d == 0) return NULL;
	max_len = len > (int)strlen(best) ? len : (int)strlen(best);
	//短名称允许 2 次编辑，长名称允许不超过一半长度，且总偏差不超过 5
	if (best_d > 2 && best_d * 2 > max_len) return NULL;
	if (best_d > 5) return NULL;
	return best;
}


