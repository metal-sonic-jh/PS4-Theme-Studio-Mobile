#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
CXX="${CXX:-clang++}"
SYS="${SYS:-}"
TARGET="${TARGET:-aarch64-unknown-linux-android24}"
OUT_DIR="${OUT_DIR:-$HOME/pkg_special_entry_layout_4_2q3}"
FIXTURE="${1:-/storage/emulated/0/Download/PS4_THEME_SPECIAL_ENTRIES}"
mkdir -p "$OUT_DIR"
ARGS=(-std=c++17 -O2 -Wall -Wextra -Werror -fPIE -pie)
if [[ -n "$SYS" ]]; then ARGS+=(--target="$TARGET" --sysroot="$SYS"); fi
SRC="$ROOT/app/src/main/cpp/pkg_engine"
"$CXX" "${ARGS[@]}" -I"$SRC" \
  "$ROOT/tests/pkg_special_entry_layout_selftest.cpp" \
  "$SRC/pkg_special_entry_analysis.cpp" "$SRC/pkg_engine_crypto.cpp" \
  -o "$OUT_DIR/pkg_special_entry_layout_stage4_2q3_test"
chmod 700 "$OUT_DIR/pkg_special_entry_layout_stage4_2q3_test"
if [[ -n "$SYS" ]]; then
  export LD_LIBRARY_PATH="$(dirname "$CXX")/../lib:$SYS/usr/lib:${LD_LIBRARY_PATH:-}"
fi
"$OUT_DIR/pkg_special_entry_layout_stage4_2q3_test" "$FIXTURE"
