#!/bin/sh
# Regression tests: every program's output and every error program's messages
# must match the expected files (outputs were verified against EduMIPS64).
cd "$(dirname "$0")"
pass=0; fail=0
for f in programs/*.bai; do
  exp="${f%.bai}.expected"
  if ../baic "$f" 2>/dev/null | cmp -s - "$exp"; then pass=$((pass+1)); else echo "FAIL $f"; fail=$((fail+1)); fi
  rm -f "${f%.bai}.s"
done
for f in errors/*.bai; do
  exp="${f%.bai}.expected"
  (cd errors && ../../baic -S "$(basename "$f")" 2>&1 >/dev/null) | cmp -s - "$exp" && pass=$((pass+1)) || { echo "FAIL $f"; fail=$((fail+1)); }
done
echo "$pass passed, $fail failed"
[ "$fail" -eq 0 ]
