#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
CXX="${CXX:-clang++}"
OUT_DIR="${OUT_DIR:-$HOME/ps4_theme_special_candidate_integration_test}"
mkdir -p "$OUT_DIR"
: "${SYS:?Set SYS to the Android NDK sysroot}"
"$CXX" --target=aarch64-unknown-linux-android24 --sysroot="$SYS" \
  -std=c++17 -O2 -Wall -Wextra -Werror -fPIE -pie \
  -I"$ROOT/app/src/main/cpp/pkg_engine" \
  "$ROOT/tests/pkg_special_candidate_integration_selftest.cpp" \
  "$ROOT/app/src/main/cpp/pkg_engine/pkg_special_candidate_integration.cpp" \
  "$ROOT/app/src/main/cpp/pkg_engine/pkg_special_entries_assembler.cpp" \
  "$ROOT/app/src/main/cpp/pkg_engine/pkg_special_entry_generator.cpp" \
  "$ROOT/app/src/main/cpp/pkg_engine/pkg_license_dat_generator.cpp" \
  "$ROOT/app/src/main/cpp/pkg_engine/pkg_license_info_generator.cpp" \
  "$ROOT/app/src/main/cpp/pkg_engine/pkg_psreserved_dat_generator.cpp" \
  "$ROOT/app/src/main/cpp/pkg_engine/pkg_candidate_builder.cpp" \
  "$ROOT/app/src/main/cpp/pkg_engine/pkg_container_writer.cpp" \
  "$ROOT/app/src/main/cpp/pkg_engine/pkg_body_writer.cpp" \
  "$ROOT/app/src/main/cpp/pkg_engine/pkg_body_encryption_integration.cpp" \
  "$ROOT/app/src/main/cpp/pkg_engine/pkg_entry_encryption.cpp" \
  "$ROOT/app/src/main/cpp/pkg_engine/pkg_engine_crypto.cpp" \
  -o "$OUT_DIR/pkg_special_candidate_integration_selftest"
"$OUT_DIR/pkg_special_candidate_integration_selftest"
