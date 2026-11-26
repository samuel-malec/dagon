#!/usr/bin/env bash
#
# Negative tests for everything ct2qjs rejects AFTER the grammar: name
# resolution, operand counts checked against the declared signatures,
# call/opt/join/function-reference shape, the linear-use rules, duplicate
# declarations, the entry point, numeric literals, and unimplemented
# builtins. The grammar-level fixtures live in test/ct2qjs/{lexer,parser} and
# are run by test/run_ct2qjs_frontend.sh; that runner only checks "rejected,
# not crashed", which cannot tell WHY a fixture was rejected -- a fixture
# meant to exercise one check could silently start failing on another.
#
# So this runner is stricter: each fixture under test/ct2qjs/semantic/bad/
# starts with a line
#
#     ; expect-error: <text>
#
# and passes only if ct2qjs
#   - exits cleanly with a non-zero status (not a crash, not a hang), AND
#   - prints <text> somewhere in its error output.
#
# A short second section does the same for bad command lines (missing input
# file, missing prelude directory, missing flag argument, unknown flag,
# unwritable output), which cannot be expressed as a fixture file.
#
# Usage: test/run_ct2qjs_semantic.sh
# Override the binary with an env var if it's not in one of the usual
# build directories: CT2QJS=/path/to/ct2qjs test/run_ct2qjs_semantic.sh

set -u

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
TEST_DIR="$REPO_ROOT/test/ct2qjs/semantic/bad"
PRELUDE_DIR="$REPO_ROOT/src/cthu_core/js_dial"
TIMEOUT_SECS=10

find_bin()
{
    local name="$1"
    local override="$2"

    if [[ -n "$override" ]]; then
        if [[ -x "$override" ]]; then
            echo "$override"
            return 0
        fi
        echo "error: $name override '$override' is not an executable file" >&2
        return 1
    fi

    local candidate
    for candidate in \
        "$REPO_ROOT/cmake-build-debug/$name" \
        "$REPO_ROOT/out/build/qthu/$name" \
        "$REPO_ROOT/build/$name"
    do
        if [[ -x "$candidate" ]]; then
            echo "$candidate"
            return 0
        fi
    done

    return 1
}

CT2QJS_BIN="$(find_bin ct2qjs "${CT2QJS:-}")" || {
    echo "error: could not find a built 'ct2qjs' binary. Build it first, or point to it with CT2QJS=/path/to/ct2qjs" >&2
    exit 2
}

pass=0
fail=0
fail_names=()

# check_result <label> <exit status> <combined output> <expected error text>
check_result()
{
    local label="$1"
    local status="$2"
    local out="$3"
    local expected="$4"

    if (( status == 124 || status == 137 )); then
        echo "FAIL  $label  (hung -- killed after ${TIMEOUT_SECS}s)"
        fail=$((fail + 1))
        fail_names+=("$label")
    elif (( status >= 129 && status <= 192 )); then
        echo "FAIL  $label  (crashed, exit=$status -- likely killed by a signal)"
        echo "$out" | sed 's/^/        /'
        fail=$((fail + 1))
        fail_names+=("$label")
    elif (( status == 0 )); then
        echo "FAIL  $label  (expected to be rejected, but ct2qjs succeeded)"
        fail=$((fail + 1))
        fail_names+=("$label")
    elif [[ "$out" != *"$expected"* ]]; then
        echo "FAIL  $label  (rejected, but not with the expected error)"
        echo "        expected to contain: $expected"
        echo "        actual output:"
        echo "$out" | sed 's/^/        /'
        fail=$((fail + 1))
        fail_names+=("$label")
    else
        echo "PASS  $label"
        pass=$((pass + 1))
    fi
}

# check_cli <label> <expected error text> <ct2qjs arguments...>
check_cli()
{
    local label="$1"
    local expected="$2"
    shift 2

    local out
    out="$(timeout "$TIMEOUT_SECS" "$CT2QJS_BIN" "$@" 2>&1)"
    check_result "$label" "$?" "$out" "$expected"
}

shopt -s nullglob
ct_files=("$TEST_DIR"/*.ct)
shopt -u nullglob

if [[ ${#ct_files[@]} -eq 0 ]]; then
    echo "no .ct fixtures found under $TEST_DIR"
    exit 2
fi

echo "== semantic/bad =="
for file in "${ct_files[@]}"; do
    name="$(basename "$file")"

    expected="$(sed -n 's/^; expect-error: //p' "$file" | head -n 1)"
    if [[ -z "$expected" ]]; then
        echo "FAIL  $name  (fixture has no '; expect-error: <text>' line)"
        fail=$((fail + 1))
        fail_names+=("$name")
        continue
    fi

    out="$(timeout "$TIMEOUT_SECS" "$CT2QJS_BIN" "$file" -p "$PRELUDE_DIR" -o /dev/null 2>&1)"
    check_result "$name" "$?" "$out" "$expected"
done

echo
echo "== command line =="
GOOD_INPUT="$REPO_ROOT/test/ct2qjs/demo/stack.ct"
check_cli "cli: no arguments" "Usage:"
check_cli "cli: missing input file" "Couldn't open file at" \
    "$REPO_ROOT/test/ct2qjs/does_not_exist.ct" -p "$PRELUDE_DIR" -o /dev/null
check_cli "cli: missing prelude directory" "prelude.ct" \
    "$GOOD_INPUT" -p "$REPO_ROOT/test/ct2qjs/does_not_exist" -o /dev/null
check_cli "cli: -o without an argument" "missing argument of -o" \
    "$GOOD_INPUT" -p "$PRELUDE_DIR" -o
check_cli "cli: -p without an argument" "missing argument of -p" \
    "$GOOD_INPUT" -p
check_cli "cli: unknown flag" "invalid ct2qjs flag: --bogus" \
    "$GOOD_INPUT" -p "$PRELUDE_DIR" --bogus
check_cli "cli: unwritable output path" "failed to open file for writing" \
    "$GOOD_INPUT" -p "$PRELUDE_DIR" -o "$REPO_ROOT/test/ct2qjs/does_not_exist/out.qbc"

echo
echo "$pass passed, $fail failed"

if [[ $fail -gt 0 ]]; then
    echo "failed: ${fail_names[*]}"
    exit 1
fi

exit 0
