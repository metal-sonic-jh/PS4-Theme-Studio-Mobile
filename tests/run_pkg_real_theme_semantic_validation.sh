#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
CXX="${CXX:-clang++}"
SYS="${SYS:-}"
TARGET="${TARGET:-aarch64-unknown-linux-android24}"
ARGS=(-std=c++17 -O2 -Wall -Wextra -Werror -fPIE -pie -I"$ROOT/app/src/main/cpp/pkg_engine")
if [[ -n "$SYS" ]]; then ARGS+=(--target="$TARGET" --sysroot="$SYS"); fi
BIN="$HOME/theme_semantic_validator_test"
"$CXX" "${ARGS[@]}" \
  "$ROOT/app/src/main/cpp/pkg_engine/pfs_inner_theme_validator.cpp" \
  "$ROOT/app/src/main/cpp/pkg_engine/theme_semantic_validator.cpp" \
  "$ROOT/tests/theme_semantic_validator_test.cpp" -o "$BIN"
chmod 700 "$BIN"
LD_LIBRARY_PATH="$(dirname "$CXX")/../lib:$SYS/usr/lib:${LD_LIBRARY_PATH:-}" "$BIN"
