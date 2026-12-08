#!/usr/bin/env bash
# mayhem/test.sh — run the known-answer self-test built by mayhem/build.sh (Nuklear ships no test suite).
# Each check prints PASS/FAIL; the expected number of checks must all be reported, so a neutered
# binary (no output) fails.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SRC:=/mayhem}"
cd "$SRC"
EXPECTED=25

emit_ctrf() {
  local tool="$1" passed="$2" failed="$3" skipped="${4:-0}" pending="${5:-0}" other="${6:-0}"
  local tests=$(( passed + failed + skipped + pending + other ))
  cat > "${CTRF_REPORT:-$SRC/ctrf-report.json}" <<JSON
{
  "results": {
    "tool": { "name": "$tool" },
    "summary": {
      "tests": $tests,
      "passed": $passed,
      "failed": $failed,
      "pending": $pending,
      "skipped": $skipped,
      "other": $other
    }
  }
}
JSON
  printf 'CTRF {"results":{"tool":{"name":"%s"},"summary":{"tests":%d,"passed":%d,"failed":%d,"pending":%d,"skipped":%d,"other":%d}}}\n' \
    "$tool" "$tests" "$passed" "$failed" "$pending" "$skipped" "$other"
  [ "$failed" -eq 0 ]
}

bin="$SRC/mayhem/out/nk_selftest"
if [ ! -x "$bin" ]; then echo "missing $bin — run mayhem/build.sh" >&2; emit_ctrf nk-selftest 0 "$EXPECTED"; exit 1; fi
log=$("$bin" "$SRC/extra_font" 2>&1)
echo "$log"
passed=$(grep -c '^PASS ' <<<"$log" || true)
failed=$(grep -c '^FAIL ' <<<"$log" || true)
missing=$(( EXPECTED - passed - failed ))
[ "$missing" -gt 0 ] || missing=0
grep -q '^DONE fails=0$' <<<"$log" || [ "$failed" -gt 0 ] || failed=$(( failed + 1 ))
emit_ctrf nk-selftest "$passed" $(( failed + missing ))
