#!/usr/bin/env bash
# Runs every example and compares its output with tests/expected/<name>.txt
# Usage: tests/run_tests.sh [path-to-mmcode_test]
cd "$(dirname "$0")/.."
MM=${1:-build/mmcode_test}
pass=0; fail=0
for f in examples/*.mm; do
  n=$(basename "$f" .mm)
  out=$(echo "5 10 20 7 0" | "$MM" "$f" 2>&1)
  if [ "$out" == "$(cat tests/expected/$n.txt)" ]; then
    pass=$((pass+1))
  else
    fail=$((fail+1)); echo "FAIL $n"; echo "  got:      $out" | head -3
  fi
done
echo "examples: $pass passed, $fail failed"
[ $fail -eq 0 ]
