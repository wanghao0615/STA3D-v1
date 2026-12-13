#!/usr/bin/env bash
set -euo pipefail

package=$(cd -- "${1:?Usage: ./verify-package.sh PACKAGE_DIRECTORY WORK_DIRECTORY [C_COMPILER]}" && pwd)
mkdir -p "${2:?Specify the work directory for reports}"
work=$(cd -- "$2" && pwd)
inputs="$package/examples/common"
ldd "$package/lib/libsta3d.so.1" > "$work/dependencies.txt"
if grep -q 'not found' "$work/dependencies.txt"; then
  cat "$work/dependencies.txt" >&2
  exit 1
fi
"$package/bin/run-demo" "$work/result" > "$work/demo.log" 2>&1
grep -F 'Setup WNS -0.025032 ns' "$work/demo.log"
test "$(grep -c '^Trial .*local worst slack' "$work/demo.log")" -eq 4
grep -F 'Committed trial ' "$work/demo.log"
for name in result_default.spef result.setup.rpt result.cross_die.csv; do
  test -s "$work/$name"
done

if [[ -n "${3:-}" ]]; then
  "$3" -std=c11 -O2 "$package/examples/corners_demo/run_corners.c" -I"$package/include" \
    -L"$package/lib" -lsta3d "-Wl,-rpath,$package/lib" "-Wl,-rpath-link,$package/lib" \
    -o "$work/check-corners"
  TCL_LIBRARY="$package/share/tcl8.6" "$work/check-corners" \
    "$inputs/tech.lef" "$inputs/bottom.lef" "$inputs/upper.lef" \
    "$inputs/bottom.lib" "$inputs/upper.lib" "$inputs/design.def" "$inputs/design.v" \
    "$inputs/design.sdc" "$inputs/hbt.tsv" "$work/corner.setup.rpt" |
    tee "$work/corner.log"
  test -s "$work/corner.setup.rpt"
fi
