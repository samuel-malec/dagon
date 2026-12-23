#!/usr/bin/env bash
#
# Runs every test suite in parallel and prints one line per suite; the full
# output is shown only for a suite that fails.
#
# Usage: test/run_all.sh [--fuzz]
#   --fuzz    also run the two fuzzers in test/fuzz (needs python3 and qjs)
#
# Accepts the same binary overrides as the individual scripts: JS2CT=, CT2QJS=, BCRUN=, QJS=

set -u

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
LOG_DIR="$(mktemp -d)"
trap 'rm -rf "$LOG_DIR"' EXIT

suites=(run.sh run_js2ct.sh run_ct2qjs_frontend.sh run_js2ct_frontend.sh run_ct2qjs_semantic.sh)
if [[ "${1:-}" == "--fuzz" ]]; then
    suites+=(fuzz/js_diff.py fuzz/ct_corrupt.py)
elif [[ $# -gt 0 ]]; then
    echo "Usage: $0 [--fuzz]" >&2
    exit 2
fi

pids=()
for suite in "${suites[@]}"; do
    "$SCRIPT_DIR/$suite" > "$LOG_DIR/${suite//\//_}" 2>&1 &
    pids+=($!)
done

failed=0
for i in "${!suites[@]}"; do
    log="$LOG_DIR/${suites[$i]//\//_}"
    if wait "${pids[$i]}"; then
        printf 'PASS  %-24s %s\n' "${suites[$i]}" "$(grep -E 'passed|ok:|rejected:' "$log" | tail -n 1)"
    else
        printf 'FAIL  %s\n' "${suites[$i]}"
        sed 's/^/        /' "$log"
        failed=1
    fi
done
sort -u <(grep -h '^warning:' "$LOG_DIR"/*)

exit $failed
