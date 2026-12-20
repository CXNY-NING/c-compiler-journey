#!/usr/bin/env bash
# 端到端回归：汇编 → 链接 → 运行 → 比对 stdout
#
# 需要 x86-64 Linux 环境（WSL 或 CI 的 ubuntu-latest）。
# MinGW 是 32 位目标，汇编不了这里的 .s。
#
# 每次从原始用例重新生成汇编，再验证运行行为。
# 汇编文本基线的检查仍由 tests/run.sh 负责。

ROOT=$(cd "$(dirname "$0")/.." && pwd)
SRC="$ROOT/tests/cases"
EXP="$ROOT/tests/native/expected"
CWJ="${CWJ:-$ROOT/build/cwj.exe}"
TMP=$(mktemp -d) || exit 1
trap 'rm -rf "$TMP"' EXIT

pass=0
fail=0

for f in "$SRC"/input*; do
    [ -f "$f" ] || continue
    name=$(basename "$f")
    [[ "$name" =~ ^input[0-9]+$ ]] || continue
    base="$EXP/$name.out"

    if [ ! -f "$base" ]; then
        echo "SKIP  $name  （无期望输出基线）"
        continue
    fi

    options=()
    if [ -f "$f.options" ]; then
        mapfile -t options < <(tr -d '\r' < "$f.options")
    fi
    if ! "$CWJ" "${options[@]}" -o "$TMP/$name.s" "$f" >"$TMP/$name.compile" 2>&1; then
        echo "FAIL  $name  （编译失败）"
        sed -n '1,6p' "$TMP/$name.compile"
        fail=$((fail + 1))
        continue
    fi

    native_inputs=("$TMP/$name.s")
    if [ -f "$ROOT/tests/native/$name.c" ]; then
        native_inputs+=("$ROOT/tests/native/$name.c")
    fi
    if ! gcc -w -o "$TMP/$name" "${native_inputs[@]}" 2>"$TMP/$name.build"; then
        echo "FAIL  $name  （汇编或链接失败）"
        sed -n '1,3p' "$TMP/$name.build"
        fail=$((fail + 1))
        continue
    fi

    timeout 5s "$TMP/$name" >"$TMP/$name.out" 2>"$TMP/$name.err"
    rc=$?

    # 崩溃或非零退出：输出可能已丢失，先报退出码
    if [ "$rc" -ne 0 ]; then
        echo "FAIL  $name  （退出码 $rc）"
        fail=$((fail + 1))
        continue
    fi

    if grep -q $'\r' "$base" 2>/dev/null || grep -q $'\r' "$TMP/$name.out" 2>/dev/null; then
        tr -d '\r' < "$base" > "$TMP/$name.base"
        tr -d '\r' < "$TMP/$name.out" > "$TMP/$name.norm"
    else
        cp "$base" "$TMP/$name.base"
        cp "$TMP/$name.out" "$TMP/$name.norm"
    fi

    if cmp -s "$TMP/$name.norm" "$TMP/$name.base"; then
        echo "PASS  $name"
        pass=$((pass + 1))
    else
        echo "FAIL  $name  （输出不符）"
        # 逐行对照，最多显示 14 行
        diff -u "$TMP/$name.base" "$TMP/$name.norm" | sed -n '1,14p'
        fail=$((fail + 1))
    fi
done

echo
echo "=============================="
echo "通过 $pass   失败 $fail"

if [ "$fail" -ne 0 ]; then
    echo "端到端回归失败"
    exit 1
fi
echo "全部用例通过"
