#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
RATTLE_OPT="$ROOT_DIR/rattle_opt"
CACHE="${RATTLE_BAZEL_DISK_CACHE:-$HOME/.cache/rattle-bazel-disk-cache}"

cd "$RATTLE_OPT"
bazel test --disk_cache="$CACHE" --jobs=2 --nocache_test_results \
  @rattle_dsp_proofs//dsp_core:dsp_core_test //base:all //opt:all
bazel build --disk_cache="$CACHE" --jobs=2 \
  //:fast_obj_bridge //:libfast_obj_rattle.so

mkdir -p "$RATTLE_OPT/build"
cp -f "$RATTLE_OPT/bazel-bin/libfast_obj_rattle.so" "$RATTLE_OPT/build/"

gcc -O3 -std=c11 -fno-fast-math -ffp-contract=off -Wall -Wextra -Werror \
  -I"$RATTLE_OPT/include" \
  "$RATTLE_OPT/harness/test_rattle_ffi.c" \
  -L"$RATTLE_OPT/build" -Wl,-rpath,"$RATTLE_OPT/build" -lfast_obj_rattle -lm \
  -o "$RATTLE_OPT/build/test_rattle_ffi"
"$RATTLE_OPT/build/test_rattle_ffi"
