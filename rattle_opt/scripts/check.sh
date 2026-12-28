#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
RATTLE_OPT="$ROOT/rattle_opt"
CACHE="${RATTLE_BAZEL_DISK_CACHE:-$HOME/.cache/rattle-bazel-disk-cache}"

echo "=== 1. Rattle proof verification & bridge build ==="
(
  cd "$RATTLE_OPT"
  bazel test --disk_cache="$CACHE" --local_resources=cpu=4 --nocache_test_results //...
  bazel build --disk_cache="$CACHE" --local_resources=cpu=4 //:tree_sitter_rsx_bridge //:libtree_sitter_rsx_rattle.so
)

mkdir -p "$RATTLE_OPT/build"
cp -f "$RATTLE_OPT/bazel-bin/libtree_sitter_rsx_rattle.so" "$RATTLE_OPT/build/"

echo "=== 2. Direct C++ FFI parity check ==="
g++ -O3 -std=c++11 -Wall -Wextra -I"$ROOT/src" -I"$RATTLE_OPT/include" \
  "$RATTLE_OPT/c_harness/test_rattle_ffi.cc" "$ROOT/src/scanner.cc" \
  -L"$RATTLE_OPT/build" -Wl,-rpath,"$RATTLE_OPT/build" -ltree_sitter_rsx_rattle \
  -o "$RATTLE_OPT/build/test_rattle_ffi"
"$RATTLE_OPT/build/test_rattle_ffi"

echo "=== 3. Pinned CPU-0 FFI benchmark ==="
g++ -O3 -std=c++11 -Wall -Wextra -I"$ROOT/src" -I"$RATTLE_OPT/include" \
  "$RATTLE_OPT/c_harness/bench_rattle_ffi.cc" \
  -L"$RATTLE_OPT/build" -Wl,-rpath,"$RATTLE_OPT/build" -ltree_sitter_rsx_rattle \
  -o "$RATTLE_OPT/build/bench_rattle_ffi"
flock /tmp/rattlecage-bench-cpu0.lock taskset -c 0 "$RATTLE_OPT/build/bench_rattle_ffi"

echo "=== 4. dup_scan check ==="
python3 /home/offlineartisan/rattle/docs/dsp/tools/dup_scan.py --min 2 --extra "$RATTLE_OPT"

echo "=== 5. Cargo test ==="
(cd "$ROOT" && cargo test)

echo "ALL CHECKS PASSED"
