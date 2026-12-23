#!/usr/bin/env bash
#
# Compiles and runs every .ct fixture under test/ct2qjs/demo/ through ct2qjs and bcrun
#
# Usage: test/run.sh
# Override the binaries with env vars if they're not in one of the usual
# build directories: CT2QJS=/path/to/ct2qjs BCRUN=/path/to/bcrun test/run.sh

set -u

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
TEST_DIR="$REPO_ROOT/test/ct2qjs/demo"
PRELUDE_DIR="$REPO_ROOT/src/cthu_core/js_dial"

source "$SCRIPT_DIR/common.sh"

CT2QJS_BIN="$(find_bin ct2qjs "${CT2QJS:-}")" || {
    echo "error: could not find a built 'ct2qjs' binary. Build it first, or point to it with CT2QJS=/path/to/ct2qjs" >&2
    exit 2
}
BCRUN_BIN="$(find_bin bcrun "${BCRUN:-}")" || {
    echo "error: could not find a built 'bcrun' binary. Build it first, or point to it with BCRUN=/path/to/bcrun" >&2
    exit 2
}

pass=0
fail=0
fail_names=()

shopt -s nullglob
ct_files=("$TEST_DIR"/*.ct)
shopt -u nullglob

if [[ ${#ct_files[@]} -eq 0 ]]; then
    echo "no .ct fixtures found under $TEST_DIR"
    exit 2
fi

for ct_file in "${ct_files[@]}"; do
    name="$(basename "$ct_file")"
    tmp_qbc="$(mktemp)"

    if ! compile_out="$("$CT2QJS_BIN" "$ct_file" -p "$PRELUDE_DIR" -o "$tmp_qbc" 2>&1)"; then
        echo "FAIL  $name  (compile error)"
        echo "$compile_out" | sed 's/^/        /'
        fail=$((fail + 1))
        fail_names+=("$name")
        rm -f "$tmp_qbc"
        continue
    fi

    if run_out="$("$BCRUN_BIN" "$tmp_qbc" 2>&1)"; then
        echo "PASS  $name"
        pass=$((pass + 1))
    else
        echo "FAIL  $name  (assert failed at runtime)"
        fail=$((fail + 1))
        fail_names+=("$name")
    fi

    rm -f "$tmp_qbc"
done

echo
echo "$pass passed, $fail failed"

if [[ $fail -gt 0 ]]; then
    echo "failed: ${fail_names[*]}"
    exit 1
fi

exit 0
