#!/usr/bin/env bash
# ============================================================
# ACWJ-C 回归测试
#
# 用法：
#   ./tests/run.sh            # 跑全部用例
#   ./tests/run.sh --build    # 先构建再测试
#
# Snapshot checks. See tests/run_native.sh for execution tests.
cd "$(dirname "$0")/.." || exit 1
ROOT=$(pwd -P)
HOST_OS=$(uname -s)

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

load_options() {
    options=()
    if [ -f "$1.options" ]; then
        mapfile -t options < <(tr -d '\r' < "$1.options")
    fi
    if [ "$HOST_OS" != Linux ] && [[ " ${options[*]} " == *" --cpp "* ]]; then
        echo "SKIP  $2  （--cpp 需要 Linux 或 WSL）"
        return 1
    fi
}

normalize_cpp_path() {
    local line
    while IFS= read -r line || [ -n "$line" ]; do
        printf '%s\n' "${line//"$ROOT/"/}"
    done
}

for case_file in "$ROOT"/tests/cases/input*; do
    [ -e "$case_file" ] || continue
    name=$(basename "$case_file")
    [[ "$name" =~ ^input[0-9]+$ ]] || continue
    load_options "$case_file" "$name" || continue
    golden="$ROOT/tests/expected/$name.s"

    # 编译器写死输出 out.s，故在独立工作目录中运行
    ( cd "$WORK" && rm -f out.s && "$CWJ" "${options[@]}" "$case_file" >/dev/null 2>&1 )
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

# ---- 记号流回归：--dump-tokens 输出按字节比对 ----
# 类型名与标识符都是 UTF-8，基线与实际输出按字节比对
DUMP_CASES="$ROOT/tests/cases"
DUMP_GOLDEN="$ROOT/tests/dump/expected"
for case_file in "$DUMP_CASES"/input*; do
    [ -e "$case_file" ] || continue
    name=$(basename "$case_file")
    [[ "$name" =~ ^input[0-9]+$ ]] || continue
    load_options "$case_file" "dump/$name" || continue
    dgolden="$DUMP_GOLDEN/$name.tokens"
    dout="$WORK/dump_$name.txt"

    ( cd "$ROOT" && "$CWJ" "${options[@]}" --dump-tokens "tests/cases/$name" >"$dout" 2>/dev/null )
    rc=$?

    if [ $rc -ne 0 ]; then
        echo "FAIL  dump/$name  （--dump-tokens 以退出码 $rc 结束）"
        fail=$((fail + 1))
        failed_list="$failed_list dump/$name"
        continue
    fi

    if [ ! -f "$dgolden" ]; then
        echo "SKIP  dump/$name  （缺少基线：$dgolden）"
        continue
    fi

    if cmp -s <(tr -d '\r' < "$dout") <(tr -d '\r' < "$dgolden"); then
        echo "PASS  dump/$name"
        pass=$((pass + 1))
    else
        echo "FAIL  dump/$name  （记号流与基线不一致）"
        fail=$((fail + 1))
        failed_list="$failed_list dump/$name"
    fi
done

# ---- 诊断输出回归：按原始字节比对 stderr ----
DIAG_CASES="$ROOT/tests/diag/cases"
DIAG_GOLDEN="$ROOT/tests/diag/expected"
for diag_case in "$DIAG_CASES"/*.c; do
    [ -e "$diag_case" ] || continue
    dname=$(basename "$diag_case" .c)
    drel="tests/diag/cases/$(basename "$diag_case")"
    load_options "$DIAG_CASES/$dname" "diag/$dname" || continue
    dbase="$DIAG_GOLDEN/$dname.err"
    derr="$WORK/diag_$dname.err"

    # 诊断字符串与源码原文都是 UTF-8，仍按字节比较，改动措辞必须同步基线
    rm -f "$WORK/diag_out.s"
    ( cd "$ROOT" && "$CWJ" "${options[@]}" "$drel" -o "build/testout/diag_out.s" >/dev/null 2>"$derr" )
    rc=$?

    if [ "$rc" -eq 0 ] || [ -e "$WORK/diag_out.s" ]; then
        echo "FAIL  diag/$dname  （错误用例编译成功或留下了汇编）"
        fail=$((fail + 1))
        failed_list="$failed_list diag/$dname"
        continue
    fi

    if [ ! -f "$dbase" ]; then
        echo "SKIP  diag/$dname  （缺少诊断基线：$dbase）"
        continue
    fi

    # 行尾差异：Windows 文本模式写 CRLF，Linux 写 LF，比对前统一去掉 \r；
    # 诊断正文与编码仍是逐字节比较
    if [[ " ${options[*]} " == *" --cpp "* ]]; then
        normalize_cpp_path < "$derr" > "$derr.normalized"
        derr="$derr.normalized"
    fi
    if cmp -s <(tr -d '\r' < "$derr") <(tr -d '\r' < "$dbase"); then
        echo "PASS  diag/$dname"
        pass=$((pass + 1))
    else
        echo "FAIL  diag/$dname  （诊断输出与基线不一致）"
        fail=$((fail + 1))
        failed_list="$failed_list diag/$dname"
    fi
done

# ---- AC-04：期望记号集合必须包含正确记号 ----
# 记号名是 ASCII 单引号串，可直接按字节匹配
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

# ---- AC-05：三处独立错误必须全部报出，且不产出汇编 ----
# 一条源码里放未声明变量、缺分号、缺右括号三处互不相干的错误，
# 断言三条都进 stderr、退出码为 1、目标文件没有被留下。
AC05_ERR="$WORK/ac05_three.err"
( cd "$ROOT" && rm -f "$WORK/ac05_out.s" && "$CWJ" "tests/diag/cases/multi_three.c" -o "build/testout/ac05_out.s" >/dev/null 2>"$AC05_ERR" )
ac05_rc=$?
ac05_cnt=$(grep -c "error:" "$AC05_ERR" 2>/dev/null || true)
if [ "$ac05_rc" -eq 1 ] && [ "${ac05_cnt:-0}" -eq 3 ] && [ ! -f "$WORK/ac05_out.s" ]; then
    echo "PASS  AC-05/multi_three"
    pass=$((pass + 1))
else
    echo "FAIL  AC-05/multi_three  （期望 3 条错误且无汇编输出，实际退出码 $ac05_rc、$ac05_cnt 条）"
    fail=$((fail + 1))
    failed_list="$failed_list AC-05/multi_three"
fi

# ---- 编译驱动：AST 转储不写汇编，致命错误保留旧输出 ----
ast_out="$WORK/ast_out.s"
if "$CWJ" --dump-ast -o "$ast_out" "tests/cases/input26" >"$WORK/input26.ast" &&
   grep -q 'switch @' "$WORK/input26.ast" && grep -q 'continue @' "$WORK/input26.ast" &&
   [ ! -e "$ast_out" ]; then
    echo "PASS  driver/dump_ast"
    pass=$((pass + 1))
else
    echo "FAIL  driver/dump_ast"
    fail=$((fail + 1))
    failed_list="$failed_list driver/dump_ast"
fi

existing="$WORK/existing.s"
printf 'previous output\n' >"$existing"
if ! "$CWJ" -o "$existing" "tests/diag/cases/bad_literal.c" 2>"$WORK/fatal.err" &&
   cmp -s "$existing" <(printf 'previous output\n') &&
   grep -q 'E100' "$WORK/fatal.err"; then
    echo "PASS  driver/fatal_output"
    pass=$((pass + 1))
else
    echo "FAIL  driver/fatal_output"
    fail=$((fail + 1))
    failed_list="$failed_list driver/fatal_output"
fi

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
