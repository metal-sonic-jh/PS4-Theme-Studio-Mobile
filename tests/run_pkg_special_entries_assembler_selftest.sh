#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
CXX="${CXX:-clang++}"
OUT_DIR="${OUT_DIR:-$HOME/ps4_theme_special_assembler_test}"
mkdir -p "$OUT_DIR"
: "${SYS:?Set SYS to the Android NDK sysroot}"
: "${PS4_THEME_SPECIAL_DIR:?Set PS4_THEME_SPECIAL_DIR to extracted reference entries}"
"$CXX" --target=aarch64-unknown-linux-android24 --sysroot="$SYS" \
  -std=c++17 -O2 -Wall -Wextra -Werror -fPIE -pie \
  -I"$ROOT/app/src/main/cpp/pkg_engine" \
  "$ROOT/tests/pkg_special_entries_assembler_selftest.cpp" \
  "$ROOT/app/src/main/cpp/pkg_engine/pkg_special_entries_assembler.cpp" \
  "$ROOT/app/src/main/cpp/pkg_engine/pkg_special_entry_generator.cpp" \
  "$ROOT/app/src/main/cpp/pkg_engine/pkg_license_dat_generator.cpp" \
  "$ROOT/app/src/main/cpp/pkg_engine/pkg_license_info_generator.cpp" \
  "$ROOT/app/src/main/cpp/pkg_engine/pkg_psreserved_dat_generator.cpp" \
  "$ROOT/app/src/main/cpp/pkg_engine/pkg_engine_crypto.cpp" \
  -o "$OUT_DIR/pkg_special_entries_assembler_selftest"
"$OUT_DIR/pkg_special_entries_assembler_selftest" "$PS4_THEME_SPECIAL_DIR"
