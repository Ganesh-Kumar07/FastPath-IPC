#!/bin/bash
set -euo pipefail

PROJECT_ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$PROJECT_ROOT"

RESULT_DIR="benchmark/results"
mkdir -p "$RESULT_DIR"

REGRESSION_RESULT="$RESULT_DIR/pipe_regression_result.txt"
POLL_RESULT="$RESULT_DIR/pipe_poll_result.txt"

echo "FastPath IPC Validation"
echo "======================="
echo
echo "Kernel: $(uname -r)"
echo

echo "=== PIPE REGRESSION ==="
./benchmark/pipe_regression | tee "$REGRESSION_RESULT"

echo
echo "=== POLL VALIDATION ==="
./benchmark/pipe_poll_test | tee "$POLL_RESULT"

echo
echo "=== VALIDATION SUMMARY ==="

if grep -q "PIPE REGRESSION: PASS" "$REGRESSION_RESULT"; then
    echo "Pipe regression : PASS"
else
    echo "Pipe regression : FAIL"
    exit 1
fi

if grep -q "POLL TEST: PASS" "$POLL_RESULT"; then
    echo "Poll validation  : PASS"
else
    echo "Poll validation  : FAIL"
    exit 1
fi

echo
echo "All FastPath validation tests passed."
