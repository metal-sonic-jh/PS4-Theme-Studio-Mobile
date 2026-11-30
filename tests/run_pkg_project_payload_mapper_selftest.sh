#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
CXX="${CXX:-clang++}"
SYS="${SYS:-}"
TARGET="${TARGET:-aarch64-unknown-linux-android24}"
THEME_ROOT="${THEME_ROOT:-}"
if [[ -z "$THEME_ROOT" || ! -d "$THEME_ROOT" ]]; then
  echo "ERROR: THEME_ROOT must point to an existing static-theme project." >&2
  exit 2
fi
SRC="$ROOT/app/src/main/cpp/pkg_engine"
ARGS=(-std=c++17 -O2 -Wall -Wextra -Werror -fPIE -pie -I"$SRC")
if [[ -n "$SYS" ]]; then ARGS+=(--target="$TARGET" --sysroot="$SYS"); fi
BIN="$HOME/pkg_project_payload_mapper_test"
"$CXX" "${ARGS[@]}" \
  "$ROOT/tests/pkg_project_payload_mapper_selftest.cpp" \
  "$SRC/pkg_project_payloads.cpp" \
  "$SRC/pkg_project_source.cpp" \
  "$SRC/theme_semantic_validator.cpp" \
  -o "$BIN"
chmod 700 "$BIN"
if [[ -n "$SYS" ]]; then
  export LD_LIBRARY_PATH="$(dirname "$CXX")/../lib:$SYS/usr/lib:${LD_LIBRARY_PATH:-}"
fi
"$BIN" "$THEME_ROOT"
