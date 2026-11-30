#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
CXX="${CXX:-clang++}"
SYS="${SYS:-}"
TARGET="${TARGET:-aarch64-unknown-linux-android24}"
THEME_ROOT="${THEME_ROOT:-}"
if [[ -z "$THEME_ROOT" || ! -d "$THEME_ROOT" ]]; then
  echo "ERROR: THEME_ROOT must point to an existing theme project directory." >&2
  exit 2
fi
ARGS=(-std=c++17 -O2 -Wall -Wextra -Werror -fPIE -pie -I"$ROOT/app/src/main/cpp/pkg_engine")
if [[ -n "$SYS" ]]; then ARGS+=(--target="$TARGET" --sysroot="$SYS"); fi
BIN="$HOME/pkg_project_source_semantic_gate_test"
"$CXX" "${ARGS[@]}" \
  "$ROOT/app/src/main/cpp/pkg_engine/pkg_project_source.cpp" \
  "$ROOT/app/src/main/cpp/pkg_engine/theme_semantic_validator.cpp" \
  "$ROOT/tests/pkg_project_source_semantic_gate_test.cpp" -o "$BIN"
chmod 700 "$BIN"
LD_LIBRARY_PATH="$(dirname "$CXX")/../lib:$SYS/usr/lib:${LD_LIBRARY_PATH:-}" "$BIN" "$THEME_ROOT"
