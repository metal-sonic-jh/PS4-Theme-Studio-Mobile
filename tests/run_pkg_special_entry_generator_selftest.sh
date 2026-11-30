#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
CXX="${CXX:-clang++}"
SYS="${SYS:-}"
TARGET="${TARGET:-aarch64-unknown-linux-android24}"
OUT_DIR="${OUT_DIR:-$HOME/pkg_special_entry_generator_4_2q4}"
mkdir -p "$OUT_DIR"
ARGS=(-std=c++17 -O2 -Wall -Wextra -Werror -fPIE -pie)
if [[ -n "$SYS" ]]; then ARGS+=(--target="$TARGET" --sysroot="$SYS"); fi
SRC="$ROOT/app/src/main/cpp/pkg_engine"
"$CXX" "${ARGS[@]}" -I"$SRC" \
  "$ROOT/tests/pkg_special_entry_generator_selftest.cpp" \
  "$SRC/pkg_special_entry_generator.cpp" "$SRC/pkg_engine_crypto.cpp" \
  -o "$OUT_DIR/pkg_special_entry_generator_stage4_2q4_test"
chmod 700 "$OUT_DIR/pkg_special_entry_generator_stage4_2q4_test"
if [[ -n "$SYS" ]]; then
  export LD_LIBRARY_PATH="$(dirname "$CXX")/../lib:$SYS/usr/lib:${LD_LIBRARY_PATH:-}"
fi
"$OUT_DIR/pkg_special_entry_generator_stage4_2q4_test" "${1:?reference special-entry directory required}"
