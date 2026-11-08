#!/usr/bin/env bash
# ============================================================
# ACWJ-C 回归测试
#
# 用法：
#   ./tests/run.sh            # 跑全部用例
#   ./tests/run.sh --build    # 先构建再测试
#
# 测试策略（M0 阶段）：
#   采用「汇编文本快照比对」——把编译器生成的 .s 与 tests/expected/ 下的
#   golden 文件逐字节比对。基线快照取自重构前的输出，用于防止回归。
#
#   注意：当前 MinGW 为 32 位，无法汇编 x86-64 目标代码，因此暂不能做
#   「编译 -> 运行 -> 比对程序输出」的端到端测试。待引入 64 位工具链
#   （MinGW-w64 / MSYS2 / Linux）后，应升级为端到端比对，那才是真正
#   验证语义正确性的方式。见 docs/执行路线图.md。
# ============================================================
cd "$(dirname "$0")/.." || exit 1
ROOT=$(pwd)

if [ "$1" = "--build" ]; then
    ./build.sh || exit 1
fi

CWJ="$ROOT/build/cwj.exe"
if [ ! -x "$CWJ" ]; then
    echo "找不到编译器 $CWJ，请先运行 ./build.sh"
    exit 1
fi

WORK="$ROOT/build/testout"
mkdir -p "$WORK"
rm -f "$WORK"/*.s

pass=0
fail=0
failed_list=""

for case_file in "$ROOT"/tests/cases/input*; do
    [ -e "$case_file" ] || continue
    name=$(basename "$case_file")
    golden="$ROOT/tests/expected/$name.s"

    # 编译器写死输出 out.s，故在独立工作目录中运行
    ( cd "$WORK" && rm -f out.s && "$CWJ" "$case_file" >/dev/null 2>&1 )
    rc=$?

    if [ $rc -ne 0 ]; then
        echo "FAIL  $name  （编译器以退出码 $rc 结束）"
        fail=$((fail + 1))
        failed_list="$failed_list $name"
        continue
    fi

    if [ ! -f "$golden" ]; then
        echo "SKIP  $name  （缺少 golden 快照：$golden）"
        continue
    fi

    if diff -q "$WORK/out.s" "$golden" >/dev/null 2>&1; then
        echo "PASS  $name"
        pass=$((pass + 1))
    else
        echo "FAIL  $name  （汇编输出与 golden 不一致）"
        echo "        diff: diff $WORK/out.s $golden"
        fail=$((fail + 1))
        failed_list="$failed_list $name"
    fi
done

# ---- 诊断输出回归：按原始字节比对 stderr ----
DIAG_CASES="$ROOT/tests/diag/cases"
DIAG_GOLDEN="$ROOT/tests/diag/expected"
for diag_case in "$DIAG_CASES"/*.c; do
    [ -e "$diag_case" ] || continue
    dname=$(basename "$diag_case" .c)
    drel="tests/diag/cases/$(basename "$diag_case")"
    dbase="$DIAG_GOLDEN/$dname.err"
    derr="$WORK/diag_$dname.err"

    # 诊断字符串为 GBK、源码原文为 UTF-8，基线含混合编码，必须用字节比较
    ( cd "$ROOT" && "$CWJ" "$drel" -o "build/testout/diag_out.s" >/dev/null 2>"$derr" )
    rc=$?

    if [ $rc -eq 0 ]; then
        echo "FAIL  diag/$dname  （错误用例却编译成功）"
        fail=$((fail + 1))
        failed_list="$failed_list diag/$dname"
        continue
    fi

    if [ ! -f "$dbase" ]; then
        echo "SKIP  diag/$dname  （缺少诊断基线：$dbase）"
        continue
    fi

    if cmp -s "$derr" "$dbase"; then
        echo "PASS  diag/$dname"
        pass=$((pass + 1))
    else
        echo "FAIL  diag/$dname  （诊断输出与基线不一致）"
        fail=$((fail + 1))
        failed_list="$failed_list diag/$dname"
    fi
done

# ---- AC-04：期望记号集合必须包含正确记号 ----
# 基线是 GBK 字节，记号名用 ASCII 单引号串，可直接按字节匹配
AC04_CASES=(
    "e201_missing_semi|';'"
    "e201_stmt_start|'print'"
    "e201_func_start|'void'"
    "e201_missing_rparen|')'"
    "e201_missing_lbrace|'{'"
    "e201_unclosed_block|'}'"
    "e201_expr_follow|'+'"
)
for ac_item in "${AC04_CASES[@]}"; do
    ac_name=${ac_item%%|*}
    ac_token=${ac_item#*|}
    ac_err="$WORK/diag_$ac_name.err"
    if [ ! -f "$ac_err" ]; then
        echo "FAIL  AC-04/$ac_name  （缺少诊断输出）"
        fail=$((fail + 1))
        failed_list="$failed_list AC-04/$ac_name"
    elif grep -Fq "$ac_token" "$ac_err"; then
        echo "PASS  AC-04/$ac_name"
        pass=$((pass + 1))
    else
        echo "FAIL  AC-04/$ac_name  （期望集合未包含 $ac_token）"
        fail=$((fail + 1))
        failed_list="$failed_list AC-04/$ac_name"
    fi
done

echo
echo "=============================="
echo "通过 $pass   失败 $fail"
if [ $fail -eq 0 ]; then
    echo "全部用例通过"
    exit 0
else
    echo "失败用例：$failed_list"
    exit 1
fi
