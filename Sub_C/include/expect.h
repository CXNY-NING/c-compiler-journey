#ifndef Expect
#define Expect

#include "token.h"
#include <bitset>

using ExpectSet = std::bitset<128>;

//记号集合用位图表示，第 t 位对应枚举 tokens 中的记号 t。
#define EXPECT_BIT(t) (ExpectSet().set(t))
#define EXPECT_ONE(t) EXPECT_BIT(t)

//按当前文法反推的 FIRST / FOLLOW 期望集
extern const ExpectSet EXPECT_SET_FUNC_START;
extern const ExpectSet EXPECT_SET_STMT_FIRST;
extern const ExpectSet EXPECT_SET_EXPR_FIRST;
extern const ExpectSet EXPECT_SET_EXPR_FOLLOW;
extern const ExpectSet EXPECT_SET_COMPARISON;

//记号显示名，替代带空格、且越界会读到空指针的 tokens_type
const char* token_display_name(int t);
//集合是否含某记号，供验收自查
int expect_set_contains(const ExpectSet& set, int t);
//把集合渲染成 "'a'、'b'、…"，返回静态缓冲
const char* expect_set_text(const ExpectSet& set);
//报出期望记号与实际记号不符，单元素集合沿用简短文案
void expect_error(int line, int col, const ExpectSet& set, int actual, long long actual_value);

#endif // !Expect
