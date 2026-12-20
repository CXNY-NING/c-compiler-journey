#ifndef UTF8IO
#define UTF8IO

#include<stdio.h>
#include<stdlib.h>
#include<wchar.h>

//路径统一按 UTF-8 传递。
//Windows 的 fopen 按 ANSI 代码页解释窄字符串，含中文的路径会打不开，
//这里先转成宽字符再走 _wfopen；其他平台直接用 fopen。
#define CWJ_UTF8_CODEPAGE 65001
#define CWJ_ANSI_CODEPAGE 0

#ifdef _WIN32
extern "C" __declspec(dllimport) int __stdcall MultiByteToWideChar(
	unsigned int, unsigned long, const char*, int, unsigned short*, int);

#if defined(__GNUC__)
//MinGW 的 stdio.h 没有声明 _wfopen，自己补一条；MSVC 的 stdio.h 里已有
extern "C" FILE* __cdecl _wfopen(const wchar_t*, const wchar_t*);
#endif

static FILE* cwj_fopen(const char* path, const char* mode)
{
	int n = MultiByteToWideChar(CWJ_UTF8_CODEPAGE, 0, path, -1, NULL, 0);
	if (n <= 0)
		return fopen(path, mode);
	unsigned short* wp = (unsigned short*)malloc(n * sizeof(unsigned short));
	if (wp == NULL)
		return NULL;
	MultiByteToWideChar(CWJ_UTF8_CODEPAGE, 0, path, -1, wp, n);

	wchar_t wm[8];
	int i = 0;
	for (; mode[i] && i < 7; i++)
		wm[i] = (wchar_t)(unsigned char)mode[i];
	wm[i] = 0;

	FILE* f = _wfopen((const wchar_t*)wp, wm);
	free(wp);
	return f;
}
#else
#define cwj_fopen fopen
#endif

#endif // !UTF8IO
