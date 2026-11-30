#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
CXX="${CXX:-clang++}"
SYS="${SYS:-}"
TARGET="${TARGET:-aarch64-unknown-linux-android24}"
OUT_DIR="${OUT_DIR:-$HOME/pkg_license_info_4_2q5}"
SPECIAL_DIR="${1:-}"
if [[ -z "$SPECIAL_DIR" ]]; then
  echo "Usage: bash tests/run_pkg_license_info_generator_selftest.sh <special-entry-directory>" >&2
  exit 2
fi
mkdir -p "$OUT_DIR"
ARGS=(-std=c++17 -O2 -Wall -Wextra -Werror -fPIE -pie)
if [[ -n "$SYS" ]]; then ARGS+=(--target="$TARGET" --sysroot="$SYS"); fi
SRC="$ROOT/app/src/main/cpp/pkg_engine"
"$CXX" "${ARGS[@]}" -I"$SRC" \
  "$ROOT/tests/pkg_license_info_generator_selftest.cpp" \
  "$SRC/pkg_license_info_generator.cpp" \
  -o "$OUT_DIR/pkg_license_info_stage4_2q5_test"
chmod 700 "$OUT_DIR/pkg_license_info_stage4_2q5_test"
"$OUT_DIR/pkg_license_info_stage4_2q5_test" "$SPECIAL_DIR"
