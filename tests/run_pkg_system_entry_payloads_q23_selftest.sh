#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
CXX="${CXX:-clang++}"
SYS="${SYS:-}"
TARGET="${TARGET:-aarch64-unknown-linux-android24}"
SRC="$ROOT/app/src/main/cpp/pkg_engine"
ARGS=(-std=c++17 -O2 -Wall -Wextra -Werror -fPIE -pie -I"$SRC")
if [[ -n "$SYS" ]]; then ARGS+=(--target="$TARGET" --sysroot="$SYS"); fi
BIN="$HOME/pkg_system_entry_payloads_q23_test"
"$CXX" "${ARGS[@]}" \
  "$ROOT/tests/pkg_system_entry_payloads_q23_selftest.cpp" \
  "$SRC/pkg_system_entry_payloads.cpp" \
  -o "$BIN"
chmod 700 "$BIN"
if [[ -n "$SYS" ]]; then
  export LD_LIBRARY_PATH="$(dirname "$CXX")/../lib:$SYS/usr/lib:${LD_LIBRARY_PATH:-}"
fi
"$BIN"
