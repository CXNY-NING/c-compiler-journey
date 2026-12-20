#!/usr/bin/env bash
# Run seven demonstrations using the regression fixtures.
set -euo pipefail
cd "$(dirname "$0")/.."

usage() {
    cat <<'EOF'
用法
  bash tests/run_demo.sh --build all   构建后运行七组演示
  bash tests/run_demo.sh 4             只运行第 4 组
  bash tests/run_demo.sh --report      输出可粘贴的七组说明、源码与预期结果
  bash tests/run_demo.sh --report 4    只输出第 4 组的说明、源码与预期结果
EOF
}

mode=run
build=false
group=
for arg in "$@"; do
    case "$arg" in
        --build) build=true ;;
        --report) mode=report ;;
        -h|--help) usage; exit 0 ;;
        all|[1-7])
            if [[ -n "$group" ]]; then
                usage >&2
                exit 2
            fi
            group=$arg
            ;;
        *) usage >&2; exit 2 ;;
    esac
done
group=${group:-all}

if [[ "$mode" == run ]]; then
    if [[ $(uname -s) != Linux ]]; then
        echo '请在 WSL Ubuntu 或 Linux 中运行演示。' >&2
        exit 2
    fi
    if $build || [[ ! -x build/cwj.exe ]]; then
        bash build.sh
    fi
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
else
    if $build; then
        echo '--report 只输出说明和源码，请单独使用 --build 运行测试。' >&2
        exit 2
    fi
    printf '演示结果\n\n'
fi

run() {
    printf '$'
    printf ' %q' "$@"
    printf '\n'
    "$@"
}

source_text() {
    printf '\n源码 %s\n\n' "$1"
    cat -- "$1"
    printf '\n'
}

normal_case() {
    local name=$1 source companion expected
    source="tests/cases/$name"
    companion="tests/native/$name.c"
    expected="tests/native/expected/$name.out"

    printf '\n测试样例 %s\n' "$name"
    if [[ "$mode" == report ]]; then
        source_text "$source"
        if [[ -f "$companion" ]]; then
            source_text "$companion"
        fi
        printf '预期标准输出\n'
        cat -- "$expected"
        return
    fi

    local -a options=() inputs=("$work/$name.s")
    if [[ -f "$source.options" ]]; then
        mapfile -t options < <(tr -d '\r' < "$source.options")
    fi
    if [[ -f "$companion" ]]; then
        inputs+=("$companion")
    fi

    run ./build/cwj.exe "${options[@]}" -o "$work/$name.s" "$source"
    run gcc -o "$work/$name" "${inputs[@]}"
    printf '$ %q\n' "$work/$name"
    timeout 5s "$work/$name" >"$work/$name.out"
    cat -- "$work/$name.out"
    diff -u --strip-trailing-cr "$expected" "$work/$name.out"
    printf 'PASS %s，程序正常结束，输出与预期一致。\n' "$name"
}

error_case() {
    local name=$1 diagnostic=$2 source rc=0
    source="tests/diag/cases/$name.c"
    printf '\n错误样例 %s\n' "$name"
    if [[ "$mode" == report ]]; then
        source_text "$source"
        printf '预期诊断为“%s”。编译器退出码为 1，且不生成汇编文件。\n' "$diagnostic"
        return
    fi

    local -a options=()
    if [[ -f "tests/diag/cases/$name.options" ]]; then
        mapfile -t options < <(tr -d '\r' < "tests/diag/cases/$name.options")
    fi
    run ./build/cwj.exe "${options[@]}" -o "$work/$name.s" "$source" 2>"$work/$name.err" || rc=$?
    cat -- "$work/$name.err"
    if [[ "$rc" -ne 1 || -e "$work/$name.s" ]] || ! grep -Fq -- "$diagnostic" "$work/$name.err"; then
        printf 'FAIL %s，退出状态、诊断或产物与预期不符。\n' "$name" >&2
        return 1
    fi
    printf 'PASS %s，退出码为 1，诊断正确，未生成汇编。\n' "$name"
}

driver_checks() {
    local src="tests/cases/input26" bad="tests/diag/cases/bad_literal.c" rc=0
    if [[ "$mode" == report ]]; then
        printf '\nAST 转储检查沿用第 6 组的 input26。\n'
        if [[ "$group" == 7 ]]; then
            source_text "$src"
        fi
        printf '预期在转储中看到 switch 和 continue 节点，指定的汇编文件不会生成。\n'
        source_text "$bad"
        printf '预期报 E100，退出码为 1。编译前写入的目标文件内容 previous output 保持完整。\n'
        return
    fi

    printf '\nAST 转储检查\n'
    printf '$ ./build/cwj.exe --dump-ast -o %q %q\n' "$work/only_ast.s" "$src"
    ./build/cwj.exe --dump-ast -o "$work/only_ast.s" "$src" >"$work/input26.ast"
    if ! grep -q 'switch @' "$work/input26.ast" ||
       ! grep -q 'continue @' "$work/input26.ast" ||
       [[ -e "$work/only_ast.s" ]]; then
        echo 'FAIL AST 转储的节点或产物与预期不符。' >&2
        return 1
    fi
    grep -E 'switch @|continue @' "$work/input26.ast"
    echo 'PASS AST 转储包含所需节点，未生成汇编。'

    printf '\n已有输出保护检查\n'
    printf 'previous output\n' >"$work/keep.s"
    run ./build/cwj.exe -o "$work/keep.s" "$bad" 2>"$work/fatal.err" || rc=$?
    cat -- "$work/fatal.err"
    if [[ "$rc" -ne 1 ]] || ! grep -Fq 'E100' "$work/fatal.err" ||
       ! cmp -s "$work/keep.s" <(printf 'previous output\n'); then
        echo 'FAIL 致命诊断或已有输出文件与预期不符。' >&2
        return 1
    fi
    cat -- "$work/keep.s"
    echo 'PASS 编译失败，原输出文件内容保持完整。'
}

if [[ "$group" == all || "$group" == 1 ]]; then
    printf '\n1. 全局变量、数组与指针读写\n\n'
    printf '%s\n' 'input22 用指针修改数组元素，并验证 long 数组读写及指针距离。input28 用二级指针写入和改写指针指向，输出中的 0 对应未被局部同名变量改写的全局变量。'
    normal_case input22
    normal_case input28
fi
if [[ "$group" == all || "$group" == 2 ]]; then
    printf '\n2. 字符、字符串与表达式运算\n\n'
    printf '%s\n' 'input22 末四行的 65、10、0、67 对应字符串中的 A、换行、零字节和 C。input23 检查前置和后置自增、位运算、移位及逻辑短路。只有 1 && tick() 会调用 tick，最终的调用计数为 1。'
    if [[ "$group" == 2 ]]; then
        normal_case input22
    else
        printf '%s\n' '字符和字符串的源码与输出见第 1 组。'
    fi
    normal_case input23
fi
if [[ "$group" == all || "$group" == 3 ]]; then
    printf '\n3. 函数原型与栈传参\n\n'
    printf '%s\n' 'input24 在 main 中先调用已声明的 wide，再在文件后半部分定义它。八个实参包含嵌套调用，前六个走寄存器，后两个走栈。八个实参依次打印后，外层加法输出 125。'
    normal_case input24
    error_case bad_argument_type '第 1 个实参类型不兼容'
fi
if [[ "$group" == all || "$group" == 4 ]]; then
    printf '\n4. 结构体、联合体与类型别名\n\n'
    printf '%s\n' 'input25 验证成员访问、枚举常量和类型别名。input29 把 Sub_C 生成的汇编与 GCC 编译的辅助源码链接起来。首项 1 表示 GCC 正确读出了 Sub_C 写入的内容，随后 17、23、1 是 Sub_C 从同一组对象读回的值。'
    normal_case input25
    normal_case input29
fi
if [[ "$group" == all || "$group" == 5 ]]; then
    printf '\n5. 预处理与诊断定位\n\n'
    printf '%s\n' 'input27 启用 --cpp，读取头文件中的宏后计算出 18。错误用例检查诊断是否能指向被包含的头文件。'
    if [[ "$mode" == report ]]; then
        source_text tests/cases/cpp_control.h
        source_text tests/diag/cases/cpp_bad.h
    fi
    normal_case input27
    error_case cpp_error 'cpp_bad.h:第2行'
fi
if [[ "$group" == all || "$group" == 6 ]]; then
    printf '\n6. 循环跳转与 switch 分支\n\n'
    printf '%s\n' 'input26 检查分支贯穿、for 的 continue 和 do-while 的跳转。input30 检查两层 switch 与 while 嵌套时的跳转目标，最后一个 3 来自匹配负数 case。'
    normal_case input26
    normal_case input30
    error_case bad_default '重复的 default'
fi
if [[ "$group" == all || "$group" == 7 ]]; then
    printf '\n7. AST 转储与编译输出保护\n\n'
    printf '%s\n' '先验证转储只能得到 AST 文本，然后用未闭合的字符串触发致命诊断，检查已有汇编是否得到保留。'
    driver_checks
fi

