#include "diag.h"
#include "utf8io.h"
#include <stdlib.h>
#include <string.h>

const char *DIAG_current_file = "<unknown>";
int diag_had_error = 0;
int diag_panic = 0;//恐慌恢复标志，初值为 0
int diag_error_limited = 0;
int diag_suppressed_errors = 0;

//源码行缓存
static char *src_text = NULL;
static char **src_lines = NULL;
static int src_line_count = 0;
static int diag_error_count = 0;

//设置当前正在编译的源文件名
void diag_set_file(const char *fname)
{
    DIAG_current_file = fname;
}

//读入整份源码并按行切开，诊断时按行号取回原文
void diag_load_source(const char *fname)
{
    free(src_lines);
    free(src_text);
    src_lines = NULL;
    src_text = NULL;
    src_line_count = 0;
    FILE *f = cwj_fopen(fname, "rb");
    long size;
    long i;
    int n;
    if (!f)
        return;
    fseek(f, 0, SEEK_END);
    size = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (size <= 0)
    {
        fclose(f);
        return;
    }
    src_text = (char*)malloc((size_t)size + 1);
    if (!src_text)
    {
        fclose(f);
        return;
    }
    if (fread(src_text, 1, (size_t)size, f) != (size_t)size)
    {
        free(src_text);
        src_text = NULL;
        fclose(f);
        return;
    }
    src_text[size] = '\0';
    fclose(f);

    n = 1;
    for (i = 0; i < size; i++)
        if (src_text[i] == '\n') n++;
    src_lines = (char**)malloc(sizeof(char*) * (n + 1));
    if (!src_lines)
        return;
    src_line_count = 0;
    src_lines[src_line_count++] = src_text;
    for (i = 0; i < size; i++)
    {
        if (src_text[i] == '\n')
        {
            src_text[i] = '\0';
            if (i + 1 < size)
                src_lines[src_line_count++] = src_text + i + 1;
        }
        else if (src_text[i] == '\r')
        {
            src_text[i] = '\0';
        }
    }
}

//取第 line 行原文，行号从 1 开始
static const char *source_line(int line)
{
    if (!src_lines || line < 1 || line > src_line_count)
        return NULL;
    return src_lines[line - 1];
}

//按首字节判断一个 UTF-8 字符占几个字节
static int utf8_char_len(unsigned char c)
{
    if (c < 0x80) return 1;
    if ((c & 0xE0) == 0xC0) return 2;
    if ((c & 0xF0) == 0xE0) return 3;
    if ((c & 0xF8) == 0xF0) return 4;
    return 1;
}

//一个字符在终端里占几列，中文等东亚宽字符算 2 列
static int char_width(const unsigned char *p, int len)
{
    unsigned int cp;
    if (len == 1) return 1;
    if (len == 2)
        cp = ((p[0] & 0x1F) << 6) | (p[1] & 0x3F);
    else if (len == 3)
        cp = ((p[0] & 0x0F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F);
    else
        cp = ((p[0] & 0x07) << 18) | ((p[1] & 0x3F) << 12)
           | ((p[2] & 0x3F) << 6) | (p[3] & 0x3F);
    if ((cp >= 0x1100 && cp <= 0x115F) || (cp >= 0x2E80 && cp <= 0xA4CF)
        || (cp >= 0xAC00 && cp <= 0xD7A3) || (cp >= 0xF900 && cp <= 0xFAFF)
        || (cp >= 0xFE10 && cp <= 0xFE6F) || (cp >= 0xFF00 && cp <= 0xFF60)
        || (cp >= 0xFFE0 && cp <= 0xFFE6) || (cp >= 0x20000 && cp <= 0x3FFFD))
        return 2;
    return 1;
}

//输出源码行原文，把 Tab 展开成空格，保证与指示行对齐
static void print_source_text(const char *text)
{
    const unsigned char *p = (const unsigned char *)text;
    int disp = 0;
    while (*p)
    {
        int len, k, c;
        if (*p == '\t')
        {
            int w = 8 - (disp % 8);
            while (w-- > 0)
            {
                fputc(' ', stderr);
                disp++;
            }
            p++;
            continue;
        }
        len = utf8_char_len(*p);
        k = 1;
        while (k < len && p[k]) k++;
        for (c = 0; c < k; c++) fputc(p[c], stderr);
        disp += (k == len) ? char_width(p, len) : 1;
        p += k;
    }
    fputc('\n', stderr);
}

//算出第 col 个字符之前的显示宽度，供指示符对齐
static int column_pad(const char *text, int col)
{
    const unsigned char *p = (const unsigned char *)text;
    int chars = 0;
    int disp = 0;
    while (*p && chars < col - 1)
    {
        int len, k;
        if (*p == '\t')
        {
            disp += 8 - (disp % 8);
            p++;
            chars++;
            continue;
        }
        len = utf8_char_len(*p);
        k = 1;
        while (k < len && p[k]) k++;
        disp += (k == len) ? char_width(p, len) : 1;
        p += k;
        chars++;
    }
    return disp;
}

//打印出错行原文与列指示
static void print_source_context(int line, int col)
{
    const char *text = source_line(line);
    int pad;
    if (!text || col < 1)
        return;
    fputs("  ", stderr);
    print_source_text(text);
    pad = column_pad(text, col);
    fputs("  ", stderr);
    while (pad-- > 0)
        fputc(' ', stderr);
    fputs("^\n", stderr);
}

//根据诊断级别返回对应的文字
static const char *level_str(DiagLevel level)
{
    switch (level) 
    {
        case DIAG_FATAL:   return "fatal error";
        case DIAG_ERROR:   return "error";
        case DIAG_WARNING: return "warning";
        case DIAG_NOTE:    return "note";
    }
    return "error";
}

//输出一条诊断信息到标准错误，fatal 级别会直接退出
void diag_report(int line, int col, DiagLevel level, int code,const char *fmt, ...)
{
    va_list ap;

    //错误计数与上限：超限后只累计条数，不再逐条输出
    if (level == DIAG_ERROR)
    {
        diag_had_error = 1;
        if (diag_error_count >= DIAG_MAX_ERRORS)
        {
            diag_suppressed_errors++;
            if (!diag_error_limited)
            {
                diag_error_limited = 1;
                fprintf(stderr, "%s: 已达到 %d 条错误上限，后续诊断不再显示\n",
                        DIAG_current_file, DIAG_MAX_ERRORS);
            }
            return;
        }
        diag_error_count++;
    }
    else if (level == DIAG_FATAL)
    {
        diag_had_error = 1;
    }

    fprintf(stderr, "%s:第%d行，第%d列: %s: ",DIAG_current_file, line, col, level_str(level));
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    if (code > 0)
    {
        fprintf(stderr, " [E%d]", code);
    }
        
    fprintf(stderr, "\n");

    //错误与致命错误附上源码原文和列指示
    if ((level == DIAG_ERROR || level == DIAG_FATAL) && line > 0)
        print_source_context(line, col);

    if (level == DIAG_FATAL)
    {
        exit(1);
    }
        
}
